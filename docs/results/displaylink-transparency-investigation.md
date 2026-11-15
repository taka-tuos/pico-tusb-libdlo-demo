# 元 libdlo・DL-1xx の透過機能と未解明命令の調査

## 対象と条件

2026-11-15、透過付きスプライトに利用できる機能を探すため、元 libdlo のソースと履歴、初期解析資料、Linux/BSD ドライバを確認した。実機には接続していない。対象は本プロジェクトで使う DL-1xx 系のプロトコルであり、後世代の DisplayLink に一般化しない。

- 元 libdlo: `c9a7e4a95f59ec0b9094cce63afd69beda0aedd9`。取得できた master と全37コミット。
- 現依存 tusb_libdlo: `8124b0e6708ab4ae7720394fa317cf0efc153295`。
- 初期解析者の tubecable: `db650b417c1d9ffd9b0e5d93ac167176f337f177`。
- ZeroKVM の解析記録: 調査時 HEAD `72efe2cdc83bfea9090199624ad7de6c4e810eda`。
- Linux の `udl_proto.h` / `udl_transfer.c` / `udlfb.c`、OpenBSD の `udl.h` / `udl.c`、NetBSD の `udl.h` は調査時の公開ブランチを参照。
- ユーザーの USB-RGB/D は既存記録上 VID:PID `17e9:0151`。この識別子だけではチップの詳細や以下の機能の有無を断定しない。

## 結論

**公開実装に利用可能な透過 Blit、色キー、マスク、アルファ合成は見つからなかった。ただし、未解明命令と追加の色モード値の記録はあり、機能が存在しないとまでは判断できない。**

実機で掘るなら、まず状態値・任意の vendor descriptor・レジスタの読出しを行い、次に色モード値を一つずつ比較するのが取り掛かりやすい。未知 opcode は引数長さも不明なので、既知のコピー命令の引数を流用する根拠がない。透過スプライトへの採用判断は実機比較後になる。

## 元 libdlo で確認できたこと

### 1555 の S と 8888 の A は描画に使われない

[Guide v1.04](https://people.freedesktop.org/~berniet/Guide-v104.pdf) と `src/libdlo.h` に S ビット付き1555の入力形式がある。しかし `src/dlo_grfx.c` の `read_pixel_1555()` は `0x001f`、`0x03e0`、`0x7c00` のマスクで RGB を抽出し、`0x8000` を参照しない。

8888 の入力も、最終的に `rgb16()` / `rgb8()` が RGB 成分だけを取り出す。透明画素の書込みを飛ばす処理、宛先色との合成、透明度のデバイスへの転送はない。`dlo_bmpflags_t` にあるのは上下反転だけ。

履歴検索でも S を使う別の処理や透過命令の追加は見つからなかった。S の説明は入力形式の命名であり、チップの1555対応を示す証拠にはならない。

参照: [元 libdlo のソース](https://gitlab.freedesktop.org/archived-projects/libdlo/-/tree/c9a7e4a95f59ec0b9094cce63afd69beda0aedd9/src)。

### 公開されている描画命令は単純な書込みとコピー

元 libdlo の `dlo_grfx.h` が定義する描画 opcode は `60/61/62` と `68/69/6a` の6個。ホスト画像転送、Fill、デバイス内コピーはこれらで構成され、色キーや ROP、マスクアドレスの引数はない。

Linux の命令定義にはさらに `63/6b` の RLX があるが、これは RAW と同色繰返しを混ぜる圧縮。ゼロ長の区間を透明画素として扱う機能ではない。現 tusb_libdlo は16bit側の `6b` をすでに使う。

参照: [Linux udl_proto.h](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/udl/udl_proto.h)、[udl_transfer.c](https://github.com/torvalds/linux/blob/master/drivers/gpu/drm/udl/udl_transfer.c)。

### 暗号化された固定モード表も35個すべて確認した

元 libdlo の `dlo_data.h` にある35個の `DLO_MODE_DATA_*` を、対応する `DLO_MODE_ENABLE_*` を鍵として一時 Python スクリプトで復号した。復号方法は tubecable の `doc/dldecrypt.c` に基づく CRC12（`0x180f`、各バイトの下位ビットから入力）と12bit LFSR（タップ `0x0829`）を使用。

全表について、次の構造を assert で検査した。

- 長さはすべて146 bytes。
- 36個の `AF 20 reg val` と、最後の `AF A0` だけで構成される。
- 書き込むレジスタは `00`、`01..18`、`1b..1c`、`1f`、`23..25`、`29..2b`、`ff`。
- 色モード `reg 00` は全表で `01`。`reg ff` は `00` と `ff`。

モード表の中に未知の描画命令、1555の指定、マスク面の設定はなかった。`23..25` と `29..2b` は既知の16bit面・8bit面の stride と対応する。元 libdlo の EDID からの設定生成経路も、色モードは `00` / `01` の選択のみ。

## 実機探索の手掛かり

### 1. reg 00 の追加値：形式を切り分ける候補

ZeroKVM の DL-1x5 解析記録では、control request `C0 06 0000 0000 0004` の状態値 bit 24 により、色モード値の意味が分かれるとされる。

| 状態 bit 24 | 16bit | 24bit | 意味不明として記載された値 |
|---|---|---|---|
| 0 | `00` | `01` | `0a`, `0b` |
| 1 | `08` | `09` | `0c`, `0d` |

**この追加値が1555、透過、合成であるという根拠はない。** 追加の画素形式、出力形式などを調べる候補という位置付け。reg 00 は表示全体の設定なので、仮に1555の表示ができても、透過 Blit ができるとは限らない。

参照: [ZeroKVM の状態値と色モードの解析](https://github.com/doominator42/ZeroKVM/blob/72efe2cdc83bfea9090199624ad7de6c4e810eda/displaylink.md)。

### 2. 未解明 opcode：存在の記録はあるが用途不明

初期解析者の [commands.txt](https://github.com/floe/tubecable/blob/db650b417c1d9ffd9b0e5d93ac167176f337f177/doc/commands.txt) には次がある。

| バイト列 | 記録と限界 |
|---|---|
| `AF 40 0B` | 用途不明。`tubecable.c` の `dl_cmd_unknown()` にも生成処理がある。宛先や画像を指定する引数はこの実装にはない |
| `AF 67 / AF 6E` | ドライバコード中でのみ見た、という記録。引数長・構造・実機での効果は未記載 |

後者は原文どおりの数値。既知命令の8bit版と16bit版は通常 `+08` だが、`67` と `6e` の差は `07` で整合しない。誤記か別の subcommand なのか不明であり、勝手に `66/6e` や `67/6f` と読み替えない。

同資料は opcode の下位3bitを subcommand、bit 3を word、bit 4を圧縮として整理している。これは空き subcommand を調べる手掛かりにはなるが、「空き番号に透過コピーがある」という根拠にはならない。

次の資料を得るなら、これらを使っていたドライバの送信コードかUSBトレースが有用。引数不明の状態で `AF 6A` と同じ9 bytesを送っても、後続のバイトを別の引数として消費したり、以後のコマンド解釈が崩れたりする可能性があり、黒画面だけでは機能の有無を判断できない。

### 3. 内部レジスタと capability descriptor：読出しから始められる

tubecable の [lowlevel.txt](https://github.com/floe/tubecable/blob/db650b417c1d9ffd9b0e5d93ac167176f337f177/doc/lowlevel.txt) は、control request による64 KiBの内部アドレス空間の読出しと、`c300..c3ff` の画面レジスタ対応を記録している。これはフレームバッファ全体の読出し機能ではない。

```text
bmRequestType=C0, bRequest=04, wValue=0000, wIndex=C300+reg, wLength=1
```

OpenBSD の `udl_read_1()` もこの並びで、実際に `c484` を読む経路がある。関数の引数順は index → value なので取り違えない。

旧資料には `19..1a`、`1d..1e`、`2c..fe` などの未解明・未使用らしい領域が残る。しかし、古い資料で unknown とされた `01..0e` 等は今では表示タイミングと分かっている。unknown の語だけでは透過機能の手掛かりにならない。

ZeroKVM は任意の vendor descriptor `5f` に、描画プロトコル、DIFF / RDIFF、レジスタサイズ、チップID等の項目も記録している。対象機器が返すなら、生データを保存して機能候補を絞れる。現在のソースでこれらを取得・解釈する診断機能は追加していない。

参照: [tubecable のレジスタ定義](https://github.com/floe/tubecable/blob/db650b417c1d9ffd9b0e5d93ac167176f337f177/tubecable.h)、[OpenBSD udl.c](https://github.com/openbsd/src/blob/master/sys/dev/usb/udl.c)。

### 4. libdlo 外の圧縮機能は実在するが、透過の根拠にはならない

`AF 70/78` の差分 Huffman 圧縮と、`AF E0` の復号表ロードは初期解析資料・BSD 実装で確認できる。OpenBSD の `udl_cmd_insert_buf_comp()` は「現在の画素値 − 直前の画素値」を符号化する。宛先に残っている背景色との差分を適用する処理ではない。

また、通常の24bit表示に使う16bit面と8bit面は、RGB565と残りのRGB323を組み合わせて一つの色を作る。8bit面をアルファ面や独立したスプライト面として使えるという証拠はない。

OpenBSD の cursor 処理も、画面外に元の文字を退避して描き直し、後で復元する実装だった。透過対応のハードウェアカーソルを使っているわけではない。

参照: [解析者の論文・特に3章](https://floe.butterbrot.org/matrix/hacking/dlnk/echtler2009displaylink.pdf)、[OpenBSD の命令定義](https://github.com/openbsd/src/blob/master/sys/dev/usb/udl.h)。

## 実機での切り分け方への考察

最初に VID:PID、bcdDevice、状態4 bytes、取得できれば descriptor `5f`、`c300` 付近の読出しを保存すると、候補の色モード値と現在値を特定しやすい。未対応の読出しが STALL した場合は、データが得られた扱いにしない。

色モードの比較は、既知の表示タイミング・初期化済みのメモリ配置を保ち、候補一つにつき既知モードへ戻せる小さな診断画面で行う。状態 bit 24 が示すグループを無視して全値を走査する理由はない。reg 00 の書込み例は次の構造になる。

```text
AF 20 FF 00       レジスタ更新を保留
AF 20 00 xx       候補の色モード
AF 20 FF FF       更新を適用
AF A0            終端
```

画像は libdlo の1555変換を通すと S が消えるため、既知の `AF 68` で16bit値をそのまま送る必要がある。最上位bitだけ異なる画素対（例 `0000/8000`、`7fff/ffff`）や RGB565 / RGB555 の色見本を並べると、形式の違いを観察できる。ただし、未知モードでも2 bytes/pixelのままかは未確認。色が変化したことだけを透過と判定しない。

透過らしい変化が出たら、次の区別が必要になる。

- **書込み時の透過**: 異なる背景A・Bへ同じ画素列を書き、同じ場所で背景が残るか。
- **Blit 時の透過**: アトラスに置いた画素列を `AF 6A` で異なる背景へコピーしても背景が残るか。
- **表示時だけの特殊処理**: 書込みは通常どおりで、表示回路が特定のbitを解釈するだけではないか。通常モードへ戻した表示と比較する。

表示時だけの機能の場合、任意の裏画面に背景とスプライトを重ねる用途を満たすとは限らない。採用には少なくとも Blit の比較と、表示面切替後の再現性を確認したい。

既知モードへ戻す処理には期限を設け、USB/Wi-Fi のポーリングを続ける。復帰不能なら再初期化・アダプタの再接続で切り分ける。Pico のリセットだけで DisplayLink 側の状態も消えるとは仮定しない。

## 確認範囲と未確認事項

今回実施したのは公開ソース・履歴の調査と35個のモード表の復号・構造検査。調査結果と目次だけを追加し、ファームウェア・依存・認証情報は変更していない。文書のみの変更のためホストテスト・ARMビルドは実行していない。

対象実機のチップ詳細、状態 bit 24、descriptor `5f` の有無、レジスタ読出し、追加色モード、未知命令、透過や合成の動作はすべて未確認。現時点で通常デモに有効化できる透過機能は得られていない。

[結果の目次](README.md) · [画面外 Blit の既存調査](offscreen-blit-investigation.md)
