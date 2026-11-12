# USB-RGB/D 接続失敗の調査・修正結果

## 対象と条件

ユーザーから USB-RGB/D 接続時の次の UART ログが報告された。

```text
wifi: no SSID configured; drawing demo only
usb: mount 1 vid=17e9 pid=0151
display: claim/mode failed; reconnect adapter or reset Pico
```

このログでは USB 列挙後に失敗しているが、claim と明示的なモード設定のどちらが失敗したかは判別できない。

## コードで確認したことと変更

固定版 tusb_libdlo の `open_bulk_endpoint()` は interface + HID 記述子 + endpoint の長さを要求し、interface の次の記述子を無条件で読み飛ばす。vendor interface の直後に endpoint がある標準的な構成では、claim が `dlo_err_open` で失敗する。報告ログには上流の endpoint オープン成功ログもなく、この経路が有力な原因候補。ただし実機の configuration 記述子は取得していないため、今回の原因と断定はしない。

- SDK 非依存の記述子探索を追加。alternate setting 0 の vendor interface 内の bulk OUT を選び、各記述子の長さを検証する。
- CMake が固定版ソースの configuration 解析関数をプロジェクト側実装に置き換えたコピーを生成する。依存のリビジョンとサブモジュール内のファイルは変更していない。
- configuration の取得上限は依存側の 256 バイトのまま。それを超える場合は拒否し、ログに出す。
- endpoint の探索・オープン、claim、明示的なモード設定のログを分離。モード設定と device check の失敗は libdlo のエラー番号も出す。

## 実施した検証

2026-11-12 に以下を実行した。

- `cmake -S . -B build-host -DDEMO_HOST_ONLY=ON`、`cmake --build build-host`、`ctest --test-dir build-host --output-on-failure`：scene と usb_descriptors の 2 件が成功。
- 模擬記述子により、HID 記述子なしの 25 バイト構成、追加記述子・IN endpoint の読み飛ばし、interrupt / 非 vendor / 非選択 alternate setting の除外、切り詰め・不正な長さの拒否を確認。実機から採取した記述子によるテストではない。
- pico-sdk 2.3.1 / Arm GNU Toolchain 15.2.1、Pico W / Release で `cmake -S . -B build -DPICO_BOARD=pico_w -DCMAKE_BUILD_TYPE=Release` と `cmake --build build -j4` が成功。ELF / UF2 を生成。依存由来の警告は残る。

## ユーザーによる実機確認

2026-11-12、上記修正後にユーザーから「ok映りました」と報告があり、USB-RGB/D（報告済み VID:PID `17e9:0151`）で画面表示できたことを確認した。対象の修正コミットは `848b08f`。これはユーザーによる実機確認であり、エージェントが実機を操作した結果ではない。

## 未確認事項

修正後の UART ログと実機の configuration 記述子は未取得。表示内容の詳細、実際の解像度・リフレッシュレート、Wi-Fi 併用、抜き差し、長時間動作は未確認。

[セットアップ・実機確認手順](../getting-started.md#usb-rgbd-の-claim-失敗を調べる) · [結果の目次](README.md)
