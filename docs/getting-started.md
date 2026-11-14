# セットアップと使い方

Raspberry Pi Pico W (RP2040) の pico-sdk / C による最小の実験プロジェクトです。

- Pico の USB 端子を TinyUSB ホストとして使い、DisplayLink に提供画像4枚を使った128×128タイルのスクロール背景を表示します。
- 2.4 GHz Wi-Fi に接続し、DHCP で取得した IPv4 アドレスを UART に出力します。同じ LAN から `ping` して通信を確認できます。
- Wi-Fi 接続済みなら本体 LED が点灯します。画面にはスクロール背景、中央の回転立方体、左上のFPS・フレーム時間を描き、接続状態は UART と LED で確認します。
- Wi-Fi の接続は非同期で、30 秒でタイムアウト、失敗・切断後は 10 秒待って再接続します。
- Wi-Fi 設定なし、または CYW43 初期化失敗でも描画デモを続けます。DisplayLink 未接続でも Wi-Fi は動きます。

趣味用途の小さな出発点です。フルフレームバッファを Pico に持たず、初回にタイル素材を転送し、その後は矩形コピーの指示を送ります。更新頻度の上限は設けず、描画指示の生成とUSB転送が進む速さで連続更新します。メインループの固定1 ms待機もありません。表示モードは 640×480 / 60 Hz、出力は RGB565（16 bpp）です。`TUSB_LIBDLO_16BPP_SCANOUT=ON` をビルド設定で固定しています。libdlo のモード検索には API の都合で 24 bpp を指定し、ライブラリ側で 16 bpp 出力に切り替えます。厳密なフレームレート制御はしません。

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

背景デモは pico-sdk **2.3.1** / Arm GNU Toolchain **15.2.Rel1** でビルド確認しています（初期実装では SDK 2.2.0 を使用）。SDK はリポジトリ外に置きます。

```sh
git clone --branch 2.3.1 --depth 1 https://github.com/raspberrypi/pico-sdk.git ../pico-sdk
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
4. UART の `display: uploading four RGB565 tiles`、続いて `display: tiles uploaded; uploading glyph atlas`、`display: glyph atlas uploaded; scrolling background ready` を確認します。初期転送中は黒画面で、その後4枚の画像がタイル状に縦横スクロールします。
5. `wifi: IPv4 ...` が出たら、同じ LAN の PC から `ping <表示されたIP>` を実行します。本体 LED も確認できます。

AP のクライアント間通信制限などで ping が通らない場合があります。SSID は 2.4 GHz のものを使ってください。UART にはリンク状態の数値と接続失敗を出力しますが、パスワードは出しません。

DisplayLink は同時に 1 台だけ使います。描画エラー後はアダプターを接続し直すか Pico をリセットしてください。基本的な抜き差し処理はありますが、転送中の抜去や異なるアダプターへの交換の回復性は保証しません。USB 転送の待ち時間にも Wi-Fi のポーリングを呼びますが、libdlo の同期初期化や USB 障害時の応答時間は実機で調整する余地があります。

## 背景スクロールの構成と制限

四種の128×128タイルを5×4セル（640×512）のマップに配置し、毎フレーム全面を20～30回のblitで描き直します。
横640・縦512 pixelsでループし、読出し原点は右へ40 pixels/s、下へ25 pixels/s進みます（画面上の画像は左上へ動きます）。
時間ベースで移動し、フレームごとの固定待機は入れません。更新頻度を上げても移動速度は変わりません。元画像の境界はそのまま見えます。
背景キャッシュ・差分更新は使いません。中央の立方体は背景を描き直した後に重ねます。旧カラーバーの描画処理はホストの `scene_preview` に残しています。

DisplayLink側の表示A/Bは `0x000000` / `0x096000`、256×256の画像アトラスは `0x12c000`、256×128のグリフアトラスは `0x14c000` に置きます。
合計 `0x15c000`（1,425,408 bytes）。裏面を完成させて表示アドレスを切り替えますが、vblank同期やティアリング解消は保証しません。
アプリの容量上限は既定2 MiBで、必要ならCMakeの `-DDEMO_DISPLAY_MEMORY_BYTES=<bytes>` で指定します。
これは実測容量ではありません。アダプターの使用可能容量に合わせて設定してください。必要量を下回る場合は描画を開始しません。

素材配列128 KiBはPicoのフラッシュに置き、初回は512 bytesの作業行だけをRGBXへ展開して転送します。
固定libdloのRGB565入力経路で緑の下位ビットが変わるため、行アップロードAPIを使用しています。
画像は8行ずつ、グリフは1文字ずつ初期転送します。描画中の各タイル・文字の間、USB転送待機中もUSB/Wi-Fiの処理を継続します。
再接続時は画像・グリフとも再転送します。USB障害・転送中の抜去への回復性は実機未確認です。

## 回転する3D立方体

画面中央 `(320,240)` に透視投影した立方体を表示します。
6面には3bit RGB（Rがbit2、Gがbit1、Bがbit0）の値1～6を割り当てます。

| 値 | 面色 |
| --- | --- |
| 1 | 青 |
| 2 | 緑 |
| 3 | シアン |
| 4 | 赤 |
| 5 | マゼンタ |
| 6 | 黄 |

3軸の回転周期はX=18秒、Y=12秒、Z=30秒で、フレーム数ではなく経過時間から角度を求めます。
モデルは一辺2、カメラ距離5、焦点距離260 pixels。大きさは回転に応じて変わり、おおむね200×200 pixels以内です。
裏面を除去し、面の平均Zで遠い順に並べ、四角形を高さ1のfillへ走査線化します。
初期実装は立方体の平面四角形を直接描き、三角形への分割はしません。陰影・テクスチャ・Zバッファはありません。

背景 → 立方体 → グリフBlitによるFPS表示 → 表示面切替の順で裏面へ合成します。
各走査線の間もUSB/Wi-Fiを処理し、ポリゴン描画時間もFPS・フレーム時間の測定に含みます。
固定カメラの立方体専用で、near面をまたぐ面の切断や、一般の交差する面の正しい隠面処理には対応しません。

## FPS・フレーム時間表示

左上 `(0,0)` に、biteの8×8フォントを縦横2倍にした16×16の白文字で4行表示します。
最大範囲は384×64 pixelsで、黒背景は各行の文字列の幅だけです。右側の余白には背景や立方体が見えます。
以下は表示例で、値は毎フレーム更新します。

```text
FPS: 60.0
FRAME: 16.667 ms
DRAWCALL: 5000
CALL: 3.333 us
```

`DRAWCALL` は直前のフレームでlibdloが生成したプロトコルコマンド数です。
背景・立方体・文字の描画を走査線単位・最大256 pixels単位に分割した各コマンドに加え、
表示面切替のレジスタ書込み8個と終端 `AF A0` 1個（計9個）も含みます。
たとえば16×16の文字Blitは16コマンド、幅640の1行fillは3コマンドになります。
初期化・画像やフォントの初期転送は除外し、USB転送パケット数や描画API呼出し数とは別の値です。
`CALL` は同じフレームの `FRAME ÷ DRAWCALL` をµs単位の小数3桁に丸めた概算です。
ポーリングやUSB待機も含む平均なので、個々のコマンドの実行時間を測定した値ではありません。
初回は未測定のため各値を `--`、`--.-`、`--.---` で表示し、再接続時もリセットします。
分母が0の場合も `CALL` は `--.---` とします。

フレーム時間は、各フレームで表示切替とflushの呼出しに成功した直後の時刻どうしの間隔です。
背景・ポリゴン・文字の描画指示生成、USBの送信待ち、フレーム間のUSB/Wi-Fiポーリングを含みます。
次のフレームにその値を表示し、FPSは同じ時間の逆数を小数1桁に丸めます。
最初の測定だけは描画開始からflush後までを使います。平滑化や更新頻度の制限は加えていません。

flushは最後の非同期転送完了やモニター表示完了を待たないので、数値はアプリのフレーム送信間隔を示します。
モニターの60 Hz走査やvblank同期の測定値ではありません。文字表示自体の負荷もこの数値に含まれます。

フォントは固定サブモジュール `third_party/bite` の `bite8x8-us.bin` からASCII部分1 KiBをビルド時にC配列化します。
通常ビルドにPython等は不要です。ライセンスは同サブモジュールの `LICENSE`（MIT）を参照してください。
初期化時だけ128字を黒 `0x0000`・白 `0xffff` のRGB565へ展開し、16列×8行のグリフアトラス（64 KiB）へ転送します。
アトラス生成時に最近傍で16×16へ拡大し、Picoには1文字分512 bytesの作業領域だけを持ち、128字全体のRGB565配列は置きません。
黒・白の二色は固定libdloのRGB565入力経路でも変化しないので、グリフはRGB565形式で転送します。
表示中はビット列の読出しや文字用fillをせず、各行の文字列終端まで16×16の不透明Blitを実行します。
文字列中の空白は描きますが、右端の24文字目まで空白で埋める処理は行いません。
たとえば60.0 FPS・16.667 ms・DRAWCALL 1000・CALL 16.667 usでは54 Blit（864コマンド）となり、従来の96 Blit（1,536コマンド）から672コマンド減ります。
コマンド数はビルド時に生成するlibdloソースのコピーで計数し、固定サブモジュール内は変更しません。
背景と立方体を先に毎フレーム描き直すため、数値が短くなっても右側に前の文字は残りません。
文字のセル内は黒背景を保ち、文字のBlit時間も計測に含まれます。

## 実機なしの描画テストとプレビュー

`background_preview` のDRAWCALLは、同じシーンに初回の統計文字列を描いた直前フレームを想定し、固定RGB565エンコーダの分割規則から計算する見本です。FRAME/FPS/CALLは指定時間に基づき、実測性能ではありません。

この経路には Pico SDK、ARM コンパイラ、Wi-Fi 設定は不要です。フォント用のbiteサブモジュールと、ホストのCコンパイラ・CMakeが必要です。

```sh
git submodule update --init third_party/bite
cmake -S . -B build-host -DDEMO_HOST_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-host
ctest --test-dir build-host --output-on-failure

# 合成画像。引数はスクロール原点、直前フレーム時間（us）、立方体の経過時間（ms）
./build-host/background_preview build-host/background.ppm 127 511 16667 1500
./build-host/background_preview build-host/background-negative.ppm -1 -1

# 旧カラーバーのプレビュー。frame は四角形の位置に使用
./build-host/scene_preview build-host/online.ppm 240 online
./build-host/scene_preview build-host/offline.ppm 0 offline
```

PPM は対応する画像ビューアーで開けます。背景プレビューは同じタイル配置・クリッピング処理とRGB565素材を使い、色の丸めも反映します。プレビューのフレーム時間は指定値（省略時16,667 us）であり、ホスト描画の測定値ではありません。0を指定すると初回の未測定表示になります。立方体の経過時間は省略時1,500 ms、0を指定すると青い正面が見えます。
背景テストは代表的な正負の座標、タイル・マップ境界、32 bit整数の両端について、全画素を独立した参照計算と比較します。
被覆の漏れ・重複、矩形範囲、コピー失敗の伝播、RGB565全65,536色の展開・復元も確認します。
FPS表示のテストでは単位・丸め、初回表示、RGB565グリフと字形の向き、アトラス範囲、文字列の長さに応じた被覆、右余白の画素保持、文字列内の空白による黒背景、失敗の伝播を確認します。立方体では正面の透視投影寸法・青色、回転時の範囲と隙間、6色、失敗の伝播を確認します。旧シーンとUSB記述子のテストも維持しています。Releaseビルドでもチェックは有効です。
USBコマンドの送信、アトラスの実機配置、ページ切替、モニター互換性、無線通信そのものはこのテストの対象外です。

## 描画デモ用の画像素材

提供画像から作った128×128のRGB565タイルを `assets/tiles/` に置いています。
確認用PNG、C配列、下寄せの切り出し条件と再生成手順は [画像素材](image-assets.md) を参照してください。
再生成にはPython 3とImageMagickが必要ですが、通常のファームウェア・ホストビルドには不要です。
画像タイルは背景デモへ組込み済みです。ホスト確認とARMビルドは成功していますが、制限解除前の背景はユーザーから表示確認と「ちらつきなし」の報告があります。制限解除後の実機表示と実効FPSは未確認です。

## コードの構成

| ファイル | 役割 |
| --- | --- |
| `src/scene.c` | 旧カラーバー。ホストでの回帰テスト・プレビュー用 |
| `src/background.c` | SDK非依存のタイル配置、クリッピング、ループスクロール |
| `src/cube.c` | SDK非依存の回転・透視投影・Zソート・走査線描画 |
| `src/frame_stats.c` | SDK非依存のFPS・フレーム時間・コマンド数の整形と16×16文字描画 |
| `cmake/bite-font.cmake` | 固定フォントのASCII部分をC配列へ変換 |
| `assets/tiles/demo_tiles.c` | フラッシュへ置く四種のRGB565画像 |
| `src/display.c` | TinyUSB ホストの接続通知、libdlo 初期化・描画・転送 |
| `src/network.c` | CYW43/lwIP のポーリング、非同期接続・再接続、IP/LED |
| `src/main.c` | USB と Wi-Fi を同じループで動かす |
| `tests/scene_test.c` | ホストでの描画結果の確認 |
| `tools/scene_preview.c` | 旧カラーバーのPPM保存 |
| `tests/background_test.c` | 背景の画素、範囲、失敗伝播、色展開の検証 |
| `tests/cube_test.c` | 立方体の投影寸法、回転、色、描画範囲の検証 |
| `tests/frame_stats_test.c` | FPS表示の整形・フォント字形・背景の検証 |
| `tools/background_preview.c` | 背景をソフトウェア描画してPPMへ保存 |
| `AGENTS.md` | コミット、テスト、実機なしの作業方針 |

## 確認状況

実施済みの検証と未確認事項は [初期実装・RGB565設定の検証結果](results/initial-validation.md) を参照してください。

背景の組込みと今回の確認範囲は [背景スクロールの実装・検証結果](results/background-scroll-validation.md) を参照してください。
画面外領域からのblitとページ切替は実装済みですが、100 ms制限のあった版はユーザーから表示確認と「ちらつきなし」の報告があります。制限解除後の実機動作・実効FPSは未確認です。
回転立方体は実装済みです。[立方体描画の実装・検証結果](results/cube-validation.md) と [実装計画](rendering-demo-plan.md) を参照してください。立方体追加後の実機表示・実効FPSは未確認です。

FPS表示の組込みと検証範囲は [FPS・フレーム時間表示の検証結果](results/frame-stats-validation.md) を参照してください。

## 依存ライセンス

依存は Git サブモジュールのリビジョンで固定しています。

- [tusb_libdlo](https://github.com/ianhan/tusb_libdlo): リポジトリ全体は GPL v2、libdlo ソースには Library GPL v2 の個別表示があります。詳細は同梱の `LICENSE` / `COPYING` を参照してください。
- [tinyusb-EPx](https://github.com/ianhan/tinyusb-EPx): TinyUSB の派生版。同梱 `LICENSE` とファイルごとの表示を参照してください。
- [bite](https://github.com/taka-tuos/bite): MIT。著作権表示は `Copyright (c) 2020 kagura1050(Takaki Yoda)`。同梱の `third_party/bite/LICENSE` を参照してください。
- [pico-sdk](https://github.com/raspberrypi/pico-sdk): SDK と CYW43/lwIP などの依存にはそれぞれのライセンスが適用されます。

## USB-RGB/D の claim 失敗を調べる

`usb: mount 1 vid=17e9 pid=0151` は USB の列挙まで進んだことを示します。旧ログの `display: claim/mode failed` だけでは、デバイスの claim とモード設定のどちらが失敗したか区別できません。`wifi: no SSID configured` は描画のみで続行する通知で、この失敗の原因を示すものではありません。

固定版 libdlo には vendor インターフェースの直後に HID 用記述子があると仮定する解析があるため、プロジェクト側で configuration 解析を差し替えています。サブモジュールは変更せず、CMake がビルドディレクトリに互換ソースを生成します。vendor インターフェースの alternate setting 0 にある bulk OUT endpoint を探します。configuration の取得上限は依存側と同じ 256 バイトです。

修正版をビルド・書き込みし、UART で以下の順に進むか確認してください（アドレスと endpoint 番号は例）。

```text
display: opened bulk OUT dev=1 ep=01 packet=64
display: claimed; requesting 640x480@60
display: pages + atlas use 1425408 bytes (configured ceiling 2097152)
display: uploading four RGB565 tiles
display: tiles uploaded; uploading glyph atlas
display: glyph atlas uploaded; scrolling background ready
```

- `no bulk OUT endpoint ...`：記述子の構成・長さが想定内かを調べます。今回の USB-RGB/D の実際の記述子は未取得です。
- `cannot open bulk OUT ...`：記述子の探索には成功しましたが、TinyUSB が endpoint を開けていません。
- `claim failed ...`：claim 処理の失敗です。直前の endpoint ログも確認してください。endpoint が開いていてもメモリ確保などで失敗する場合があります。
- `mode failed: ...`：claim 後のモード設定の失敗です。エラー番号と説明を含むログを確認します。

2026-11-12 にユーザーから修正後の USB-RGB/D で画面表示できたとの報告がありました。Wi-Fi 併用や抜き差しなどは未確認です。確認範囲と未確認事項は [USB-RGB/D 接続失敗の調査・修正結果](results/usb-rgb-d-claim.md) を参照してください。
