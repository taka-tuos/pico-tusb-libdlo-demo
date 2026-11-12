# セットアップと使い方

Raspberry Pi Pico W (RP2040) の pico-sdk / C による最小の実験プロジェクトです。

- Pico の USB 端子を TinyUSB ホストとして使い、DisplayLink にカラーバーと横に動く四角形を表示します。
- 2.4 GHz Wi-Fi に接続し、DHCP で取得した IPv4 アドレスを UART に出力します。同じ LAN から `ping` して通信を確認できます。
- Wi-Fi 接続済みなら画面の帯が緑、本体 LED が点灯します。未接続なら帯がオレンジになります。
- Wi-Fi の接続は非同期で、30 秒でタイムアウト、失敗・切断後は 10 秒待って再接続します。
- Wi-Fi 設定なし、または CYW43 初期化失敗でも描画デモを続けます。DisplayLink 未接続でも Wi-Fi は動きます。

趣味用途の小さな出発点です。フルフレームバッファを Pico に持たず、矩形の描画指示だけを送ります。更新は目安 10 Hz、表示モードは 640×480 / 60 Hz、出力は RGB565（16 bpp）です。`TUSB_LIBDLO_16BPP_SCANOUT=ON` をビルド設定で固定しています。libdlo のモード検索には API の都合で 24 bpp を指定し、ライブラリ側で 16 bpp 出力に切り替えます。厳密なフレームレート制御はしません。

以下のコマンドは、特に指定がない限りプロジェクトのルートで実行します。

## 必要なものと接続

- Raspberry Pi Pico W（Pico 2 W はこの構成の対象外）
- libdlo が対応する **DisplayLink DL-1x0 / DL-1x5** 系 USB ディスプレイアダプターとモニター。一般の USB-C 映像変換器や新しい DisplayLink が使えるとは限りません。
- Pico の micro-USB 端子をホストにするケーブル／配線と、アダプターに十分な 5 V 給電。必要ならセルフパワー USB ハブ。
- ログ用の **3.3 V UART** アダプター（任意、115200 bps / 8N1）

| Pico W | 接続先 |
| --- | --- |
| GP0 / ピン1（UART TX） | UART アダプター RX |
| GP1 / ピン2（UART RX） | UART アダプター TX（ログを見るだけなら不要） |
| GND / ピン3など | UART アダプター GND |
| micro-USB のデータ線 | ホスト用ケーブル → DisplayLink、またはセルフパワーハブの upstream |

実行中の micro-USB は USB ホスト専用で、USB シリアルログには使いません。Pico 自身にも給電が必要です。VSYS から給電しても Pico の VBUS に自動で 5 V は出ません。USB ホスト側の VBUS に適切に 5 V を供給する構成を用意してください。セルフパワーハブの upstream からの逆給電は前提にしません。5 V を GPIO/3V3 に入れたり、外部 5 V と PC の USB 給電を直結したりしないでください。

## ファームウェアのビルド

CMake、C/C++ 用 Arm GNU Toolchain（`arm-none-eabi-gcc` / `g++`、newlib、libstdc++）、Python 3、Git が必要です。アプリケーションは C ですが、SDK の補助コードには C++ ツールチェーンも必要です。

pico-sdk **2.2.0** をビルド確認に使用しています。SDK はリポジトリ外に置きます。

```sh
git clone --branch 2.2.0 --depth 1 https://github.com/raspberrypi/pico-sdk.git ../pico-sdk
git -C ../pico-sdk submodule update --init --depth 1 lib/cyw43-driver lib/lwip
export PICO_SDK_PATH="$(cd ../pico-sdk && pwd)"

# このプロジェクトのルートで実行
git submodule update --init
cp config/wifi_config.example.h config/wifi_config.h
# config/wifi_config.h の SSID / PASSWORD を編集
cmake -S . -B build -DPICO_BOARD=pico_w -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
```

`config/wifi_config.h` は Git 管理対象外です。未作成なら Wi-Fi なしでもビルドできます。設定ファイルを初めて追加・削除した際は CMake の構成をやり直してください。パスワードが空ならオープンネットワーク、それ以外は WPA2-AES を使います。認証情報は生成ファームウェアにも含まれます。

USB スタックは `third_party/tinyusb` の固定版（上流サンプルと同じ `tinyusb-EPx`）を使用し、SDK 付属 TinyUSB は不要です。`tusb_libdlo` 内のサンプル用依存も不要なので、プロジェクトのサブモジュール初期化に `--recursive` は不要です。

SDK が `picotool` を取得・ビルドするため、初回構成時にはネット接続が必要になる場合があります。SDK の Bluetooth 未取得の警告は、この Wi-Fi デモでは問題ありません。UF2 が不要で ELF だけ確認する場合は `-DPICO_NO_PICOTOOL=1` を指定できます。

## 書き込みと確認

1. 実行用のホスト配線から外し、BOOTSEL を押しながら Pico W を PC に接続します。
2. `build/pico_wifi_dlo_demo.uf2` を `RPI-RP2` ドライブにコピーします。
3. PC から外し、モニター、DisplayLink、USB ホスト配線・給電を接続して起動します。
4. UART の `display: ready` と画面のカラーバー・動く白い四角を確認します。
5. `wifi: IPv4 ...` が出たら、同じ LAN の PC から `ping <表示されたIP>` を実行します。本体 LED と画面の緑の帯も確認できます。

AP のクライアント間通信制限などで ping が通らない場合があります。SSID は 2.4 GHz のものを使ってください。UART にはリンク状態の数値と接続失敗を出力しますが、パスワードは出しません。

DisplayLink は同時に 1 台だけ使います。描画エラー後はアダプターを接続し直すか Pico をリセットしてください。基本的な抜き差し処理はありますが、転送中の抜去や異なるアダプターへの交換の回復性は保証しません。USB 転送の待ち時間にも Wi-Fi のポーリングを呼びますが、libdlo の同期初期化や USB 障害時の応答時間は実機で調整する余地があります。

## 実機なしの描画テストとプレビュー

この経路には Pico SDK、ARM コンパイラ、サブモジュール、Wi-Fi 設定は不要です。ホストの C コンパイラと CMake だけで実行できます。

```sh
cmake -S . -B build-host -DDEMO_HOST_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure

# 同じ描画処理を PPM 画像に出力。frame は四角形の位置に使用
./build-host/scene_preview build-host/online.ppm 240 online
./build-host/scene_preview build-host/offline.ppm 0 offline
```

PPM は対応する画像ビューアーで開けます。プレビューは論理的な RGB 色をそのまま表示するため、実機の RGB565 による色の丸めは再現しません。テストはカラーバー、状態色、移動・折り返し、描画範囲、描画失敗の伝播を代表例で確認します。Release ビルドでもチェックは有効です。USB コマンドのエンコード、モニターの互換性、無線通信そのものはこのテストの対象外です。

## 描画デモ用の画像素材

提供画像から作った128×128のRGB565タイルを `assets/tiles/` に置いています。
確認用PNG、C配列、下寄せの切り出し条件と再生成手順は [画像素材](image-assets.md) を参照してください。
再生成にはPython 3とImageMagickが必要ですが、通常のファームウェア・ホストビルドには不要です。
画像タイルの描画処理への組込みと実機表示は未確認です。

## コードの構成

| ファイル | 役割 |
| --- | --- |
| `src/scene.c` | SDK 非依存の描画。矩形描画コールバックへ指示を出す |
| `src/display.c` | TinyUSB ホストの接続通知、libdlo 初期化・描画・転送 |
| `src/network.c` | CYW43/lwIP のポーリング、非同期接続・再接続、IP/LED |
| `src/main.c` | USB と Wi-Fi を同じループで動かす |
| `tests/scene_test.c` | ホストでの描画結果の確認 |
| `tools/scene_preview.c` | ソフトウェア描画して PPM を保存 |
| `AGENTS.md` | コミット、テスト、実機なしの作業方針 |

## 確認状況

実施済みの検証と未確認事項は [初期実装・RGB565設定の検証結果](results/initial-validation.md) を参照してください。

画面外領域とページ切替を利用する拡張の見込みは [画面外 blit・ダブルバッファリングの調査](results/offscreen-blit-investigation.md) にまとめています。現デモは表示面への直接描画で、これらの拡張は未実装・実機未確認です。

fill による 3D ポリゴンと blit による背景タイルスクロールは [実現性調査](results/rendering-demo-feasibility.md) と [実装計画](rendering-demo-plan.md) を参照してください。初期案は立方体で動作確認した後に市松球などへ広げ、128×128 の不透明タイルを毎フレーム blit で並べ直すループスクロール（背景描画の最適化なし）を組み合わせるもので、これらも未実装・実機未確認です。

## 依存ライセンス

依存は Git サブモジュールのリビジョンで固定しています。

- [tusb_libdlo](https://github.com/ianhan/tusb_libdlo): リポジトリ全体は GPL v2、libdlo ソースには Library GPL v2 の個別表示があります。詳細は同梱の `LICENSE` / `COPYING` を参照してください。
- [tinyusb-EPx](https://github.com/ianhan/tinyusb-EPx): TinyUSB の派生版。同梱 `LICENSE` とファイルごとの表示を参照してください。
- [pico-sdk](https://github.com/raspberrypi/pico-sdk): SDK と CYW43/lwIP などの依存にはそれぞれのライセンスが適用されます。

## USB-RGB/D の claim 失敗を調べる

`usb: mount 1 vid=17e9 pid=0151` は USB の列挙まで進んだことを示します。旧ログの `display: claim/mode failed` だけでは、デバイスの claim とモード設定のどちらが失敗したか区別できません。`wifi: no SSID configured` は描画のみで続行する通知で、この失敗の原因を示すものではありません。

固定版 libdlo には vendor インターフェースの直後に HID 用記述子があると仮定する解析があるため、プロジェクト側で configuration 解析を差し替えています。サブモジュールは変更せず、CMake がビルドディレクトリに互換ソースを生成します。vendor インターフェースの alternate setting 0 にある bulk OUT endpoint を探します。configuration の取得上限は依存側と同じ 256 バイトです。

修正版をビルド・書き込みし、UART で以下の順に進むか確認してください（アドレスと endpoint 番号は例）。

```text
display: opened bulk OUT dev=1 ep=01 packet=64
display: claimed; requesting 640x480@60
display: ready (640x480 request)
```

- `no bulk OUT endpoint ...`：記述子の構成・長さが想定内かを調べます。今回の USB-RGB/D の実際の記述子は未取得です。
- `cannot open bulk OUT ...`：記述子の探索には成功しましたが、TinyUSB が endpoint を開けていません。
- `claim failed ...`：claim 処理の失敗です。直前の endpoint ログも確認してください。endpoint が開いていてもメモリ確保などで失敗する場合があります。
- `mode failed: ...`：claim 後のモード設定の失敗です。エラー番号と説明を含むログを確認します。

2026-11-12 にユーザーから修正後の USB-RGB/D で画面表示できたとの報告がありました。Wi-Fi 併用や抜き差しなどは未確認です。確認範囲と未確認事項は [USB-RGB/D 接続失敗の調査・修正結果](results/usb-rgb-d-claim.md) を参照してください。
