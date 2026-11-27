# Pico W汎用基板のリソース・周辺機器・音源の調査

DisplayLink描画とWi-Fiを動かす現行デモを土台に、Wii拡張コントローラ、ゲーム素材用microSD、基板間CAN、タッチパネル用RS-232、音声出力を追加する場合の余裕を調べた。汎用の音声出力にはI²S、手持ちのヤマハ音源の実験には音源MCUとYMZ294を載せた子基板が候補になる。

## 現行ファームウェアで確認した量

コミット `6d030d7` 時点の作業ツリーをPico W、pico-sdk 2.3.1、Arm GNU Toolchain 15.2.Rel1、Releaseでビルドした。Wi-Fi接続処理を含めるため、サンプルの設定を使った。Flashと静的RAMは生成したバイナリとELFから確認した。

| 項目 | 使用量と余裕 |
| --- | --- |
| Flash | 486,840 bytes（約475 KiB / 2 MiB、23%）。残り約1.54 MiB。画像タイル128 KiBとCYW43ファームウェア約220 KiBを含む |
| 静的RAM | 30,368 bytes（約29.7 KiB）。ベクタテーブル、初期化済みデータ、BSSなどを含む |
| 実行時RAMの概算 | DisplayLink接続時のUSB送信バッファ16 KiBとCore 0のスタック予約2 KiBを加えると、主な確保量は約50 KiB。メインRAMのヒープ領域は送信バッファ確保後に約210 KiB残る計算で、ほかの動的確保やアロケータの管理分はここから消費する |
| CPU | 既定125 MHzのCore 0で描画・USB・Wi-Fiを処理する。Core 1はアプリで未使用。実機でのCPU負荷率・実効FPSは未計測 |

画面2枚と画像・文字のアトラスはDisplayLinkアダプター側に計1,425,408 bytes（約1.36 MiB）を置く。Picoは初回に素材を小分けで転送し、描画中はコピーや塗りつぶしを指示する。 [現行のメモリ配置](../getting-started.md#背景スクロールの構成と制限) · [Pico Wの仕様](https://www.raspberrypi.com/documentation/microcontrollers/pico-series.html)

ホストのプレビューに一時的に計数の出力を加えて、背景・立方体・文字のコマンド数を確認した。直前のフレーム時間を40 msとし、スクロール座標 (60, 37)・立方体の経過時間1.5秒で4,047コマンド、(125, 110)・9.5秒で3,992コマンドだった。各コマンド9 bytesと表示面切替・終端の34 bytesから、描画指示は約35～36 KiB/フレーム。USB Full Speedの公称12 Mbit/sで送るだけでも約24 msかかる計算で、USBパケットのオーバーヘッドや実機での待ち時間は含めていない。 [プレビューの計数](../../tools/background_preview.c) · [コマンド長とUSB速度の根拠](offscreen-blit-investigation.md#高速化の見積もり)

## ピン割り当ての候補

Wii拡張端子を2口とし、既存のUARTログとネイティブUSBホストを使う場合の割り当て。番号はPico WのGPIO番号。 [Pico Wピン配置](https://pip-assets.raspberrypi.com/categories/686-raspberry-pi-pico-w/documents/RP-008312-DS-3-pico-w-datasheet.pdf) · [RP2040のGPIO機能表](https://www.raspberrypi.com/documentation/pico-sdk/hardware.html#group_hardware_gpio)

| 用途 | 割り当て | 基板での考慮点 |
| --- | --- | --- |
| ログ | UART0、GP0 TX / GP1 RX | 既存の3.3 V UART |
| Wii拡張端子 | I²C0、GP4 SDA / GP5 SCL。2口目はI²C1、GP6 SDA / GP7 SCL | 3.3 V給電と各バスのプルアップ。拡張機器のアドレスが `0x52` で重なるので2口を別バスにする。 [Wii拡張端子の実装資料](https://docs.joypad.ai/input/wii/) |
| タッチパネル | UART1、GP8 TX / GP9 RX | パネルがRS-232レベルならMAX3232などで変換する。 [MAX3232](https://www.ti.com/product/MAX3232) |
| 基板間CAN | SPI1、GP12 MISO / GP13 CS / GP14 SCK / GP15 MOSI、GP10 IRQ | 外付けSPI CANコントローラとトランシーバー。バスの両端だけで有効にできる120 Ω終端を用意する。 [SPI CANコントローラの例](https://www.microchip.com/en-us/product/mcp2518fd) · [CAN終端](https://www.ti.com/lit/an/slla270/slla270.pdf) |
| microSD | SPI0、GP16 MISO / GP17 CS / GP18 SCK / GP19 MOSI | SDとCANに別々のSPIを割り当てる |
| I²S | GP20 BCLK / GP21 LRCLK / GP22 DATA | MCLK不要のDACまたはデジタル入力アンプを選ぶ |
| 音源子基板 | GP2をPIO UARTのTX、応答が必要ならGP3をRX | 発音指示や曲番号を送る。 [Pico SDKのPIO UARTサンプル](https://github.com/raspberrypi/pico-examples/blob/master/pio/uart_tx/uart_tx.pio) |

UARTログ、Wii 2口、RS-232、CAN、microSDまでで17本を使い、音声用に割り当てる前は9本残る。I²Sと双方向の音源UARTを両方使うと、空きはGP11とGP26～28の4本。GP26～28はADC入力にも使える。

## USB転送待ちとCore 1の使い方

libdloは先行のバルク転送を待つ間、`tuh_task()` の直後に登録された関数を呼び、現行アプリはここに `network_task()` を登録している。今の描画処理にもタイル・走査線・文字の間にポーリング箇所がある。 [libdloの待機ループ](../../third_party/tusb_libdlo/src/dlo_usb.c#L577) · [アプリの描画・コールバック登録](../../src/display.c)

- Wii入力は例えば10 msごとに短いタイムアウト付きで取得する。CANとUARTは受信を一度に処理する件数を区切る。転送待ちの有無にかかわらず動けるよう、共通の処理をメインループ、描画の合間、転送待ちから呼ぶ案。コールバックから呼ぶ処理は短くし、描画やUSBの再呼び出しは外側に置く。
- Core 1にSDとファイルシステムを持たせ、ゲーム素材を先読みする。小さなキューやバッファでCore 0に渡し、Core 0がDisplayLink側のアトラスへ転送する。画像アップロードは描画指示とUSB帯域を共有するため、ステージ切替時に載せるか、次に使う素材を早めに読み始める。 [現行の分割アップロード](../../src/display.c#L57)

## 音声出力の比較

| 候補 | 調べた特性と使いどころ |
| --- | --- |
| I²S DAC・アンプ | 3線のI²SでPCM効果音、BGM、ソフトPSGに共通で使える。スピーカーを直接駆動するならMAX98357A、ステレオのライン出力ならPCM5102Aが候補。どちらもMCLKなしで使える。 [MAX98357A](https://www.analog.com/en/products/MAX98357A.html) · [PCM5102A](https://www.ti.com/product/PCM5102A) |
| YMZ294 | 矩形波3音とノイズ。ミックス済みアナログ出力1本。5 V電源、マスタークロック、8 bitデータと制御線を音源MCUと同じ子基板にまとめれば、Pico側はUART 1～2本で制御できる。音源MCUに曲の進行を任せる構成にも向く。 [YMZ294資料](https://akizukidenshi.com/goodsaffix/ymz294.pdf) |
| YM2149 | 3チャンネルのアナログ出力が個別に出るため、定位や音量をチャンネル別に調整できる。加算して出す場合は外付けのミキサーが要る。 [YM2149マニュアル](https://www.vgmpf.com/Wiki/images/1/1f/YM2149_-_Manual.pdf) |
| YM2610 | FM・ADPCMを使う専用子基板向け。FM・ADPCMのアナログ出力にはYM3016 DACが必要で、ADPCM再生にはサンプルROM側の配線も要る。 [YM2610アプリケーションマニュアル](https://ajworld.net/neogeodev/ym2610am_en.html) |

Pico側はI²SにPIOの1ステートマシンとDMA 1～2チャネルを使う見込み。現行のCYW43ドライバが使うPIOの1ステートマシンとDMA 2チャネルを合わせても、ほかの拡張用にPIO 6ステートマシン・DMA 8～9チャネルが残る。48 kHz・16 bitステレオのPCMは192,000 bytes/sで、4 KiBのバッファは約21 ms分。送出のタイミングはPIO/DMAが担い、CPUが次のブロックを補充する。 [pico-extrasのI²S実装](https://github.com/raspberrypi/pico-extras/tree/master/src/rp2_common/pico_audio_i2s) · [Pico SDKのCYW43ドライバ](https://github.com/raspberrypi/pico-sdk/blob/2.3.1/src/rp2_common/pico_cyw43_driver/cyw43_bus_pio_spi.c) · [RP2040のDMA仕様](https://pip-assets.raspberrypi.com/categories/814-rp2040/documents/RP-008371-DS-2-rp2040-datasheet.pdf)

メイン基板でI²Sの3線と音源子基板用のUARTを確保しておくと、標準音声と実チップの両方を試せる。子基板の音を本体側へ戻す場合は、アナログ音声とGNDも引き出す。MAX98357Aはデジタル入力なので、同じスピーカーで両方鳴らす構成なら、I²S DACと子基板のアナログ出力を切り替え・混合し、アナログ入力アンプに入れる方法がある。 [MAX98357Aデータシート](https://www.analog.com/en/products/MAX98357A.html)

## 未確認事項

上記のピン配置での実機動作、RAMの実行時ピーク、CPU負荷率、実効FPS、音声バッファのアンダーラン、各音源の出力品質は未確認。描画とSD読み込みを重ねたときに、Wii入力の最大取得間隔、CANの受信FIFOあふれ、音声のアンダーランを確認すると、制御の分担とバッファ容量を判断できる。

[調査・検証結果の目次](README.md)
