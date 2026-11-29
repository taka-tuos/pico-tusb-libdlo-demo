# EIZO FDX1521T の RS-232C タッチ通信の初期調査

2026-11-29 に、既存の DisplayLink 描画に FDX1521T のタッチ入力を追加するため、公開資料と Linux PC 上の USB–RS-232C 接続を調べた。Pico W 側の UART とピンの候補は[汎用基板のリソース調査](pico-w-expansion-resources.md)に記載している。

## FDX1521T の公式資料

- 15 型、1024×768 の超音波表面弾性波（SAW）方式。タッチ通信は USB または RS-232C（D-Sub 9 ピン、オス）で、両方を同時には使えない。映像入力は DVI-D または VGA（D-Sub 15 ピン）。[EIZO 取扱説明書 §1-1、§6-4](https://www.eizo.co.jp/support/db/files/manuals/03V25109B1/UM-03V25109B1-JA.pdf)
- セットアップ手順はタッチ用ケーブルを接続してドライバを導入し、キャリブレーションを行う。EIZO のタッチモニター向け FAQ は RS-232C にクロスケーブルを指定している。FDX1521T の取扱説明書では RS-232C を有効化するメニューは見当たらず、通信速度やピンごとの信号割り当ても確認できなかった。[EIZO セットアップマニュアル](https://www.eizo.co.jp/support/db/files/manuals/00N0L880B1/SUM-00N0L880B1-AL.pdf) · [EIZO FAQ 1959](https://www.eizo.co.jp/support/db/faq/1959?c=&page=8&q=&t=)
- EIZO が公開している対応ドライバは GeneralTouch 製 GenTouch Software `4.2.2.1_XPAL3`。GenTouch のマニュアルでは、Windows の Diagnostics タブで RS-232C コントローラの型番とファームウェアバージョンを確認できる。掲載例は ST6001SU。[EIZO 互換性情報](https://www.eizo.co.jp/support/compati/software/win/windows10_1507/) · [GenTouch Software User Manual p.22](https://www.generaltouch.com/uploads/GenTouch-Software-User-manual.pdf)

## 通信方式を特定するための資料

- GeneralTouch は SAW/IR の単点タッチ用 Linux x86 シリアルドライバ `GTLinuxDriverTinyS_V2_0_x64.tar.gz` を掲載している。中国語版の配布リンクはこの PC から HTTP 403 を返したため、同梱文書と FDX1521T での互換性は未確認。[GeneralTouch 英語版ダウンロード一覧](https://en.generaltouch.com/support/download-2/) · [中国語版ダウンロード一覧](https://www.generaltouch.com/zh/support/download/)
- ST6001SU 搭載の別製品の仕様書に **9600 bps / 8N1** とある。GeneralTouch の 4001S 系列のコマンド資料には、タッチ、移動、離脱を表す `55 74 status xL xH yL yH zL zH checksum` の 10 バイトフレームがある。末尾は先行 9 バイトの和に `0xAA` を加えた値の下位 8 ビット。FDX1521T の内蔵コントローラの型番は未確認のため、通信設定とフレーム形式はいずれも受信結果と照合する候補。[GeneralTouch ST6001SU 搭載製品仕様書 p.2（販売店保管）](https://www.terminal-pack.ru/images/stories/tehinfo/SCTL6B19SBR%20with%20ST6001SU%20SPEC.pdf) · [GeneralTouch 4001S コマンド資料（販売店保管）](https://chelyabinsk.terminal-pack.ru/images/stories/tehinfo/Protocol%20for%20GT%20Controller%204001S%281%29.pdf)

## 接続済みの Linux PC で確認したこと

- `/dev/ttyUSB0` は QinHeng CH340（USB ID `1a86:7523`、Linux ドライバ `ch341`）として認識され、現ユーザーで開けた。
- **9600 bps / 8N1、フロー制御なし**で 5 秒と約 32 秒の受信を行い、両方とも 0 バイトだった。端末設定は受信後に復元した。シリアルデータの送信は行っていない。採取中のタッチ操作とケーブル内部の結線は未確認。
- 信号が出ない場合の切り分けは、表示中のパネルへのタップと受信時刻を対応づけて再採取し、続いてクロス結線と RS-232C の送受信を確認する。バイト列が得られたら、中央と四隅の座標変化、押下・移動・離脱の状態、フレーム長とチェックサムを照合する。初期化が必要かどうかと、Pico W での動作は未確認。

## タッチ操作と同期した再採取

同日、ユーザーがモニターを操作できる状態で、同じ `/dev/ttyUSB0` を **9600 bps / 8N1、フロー制御なし**で開いた。PCから初期化コマンドやシリアルデータを送らず、中央と四隅のタップ、中央の長押し、左から右へのドラッグを受信した。終了時に端末設定を復元した。

3,930 バイトを受信した。OS の読み取り境界をまたいで連結し、先頭から 10 バイトずつに分けたところ、393 フレームすべてが以下の形式とチェックサムに一致した。

```text
55 54 status xL xH yL yH zL zH checksum
```

- 先頭は `0x55 0x54`（ASCII の `UT`）。上記の 4001S 資料では第2バイトは小文字の `t`（`0x74`）だが、採取した FDX1521T のフレームでは大文字の `T`。
- 状態は `0x81` が押下（7件）、`0x82` が接触中（379件）、`0x84` が離脱（7件）。`0x82` は指を止めた長押し中にも続く。
- X、Y、Z はそれぞれ符号なし 16 ビットのリトルエンディアン。Z は同じ座標でも変化した。物理量としての意味は未確認。
- チェックサムは `(0xAA + 先頭9バイトの和) & 0xFF`。中央の押下例は `55 54 81 2b 04 2c 04 1b 08 56`（X=1067、Y=1068、Z=2075）。

| 操作 | 押下時の X, Y | 離脱時の X, Y | フレーム数 |
| --- | ---: | ---: | ---: |
| 中央タップ | 1067, 1068 | 1067, 1068 | 3 |
| 左上タップ | 528, 1467 | 528, 1467 | 15 |
| 右上タップ | 1718, 1517 | 1718, 1517 | 13 |
| 左下タップ | 496, 680 | 496, 680 | 11 |
| 右下タップ | 1722, 688 | 1722, 688 | 14 |
| 中央長押し | 1056, 1151 | 1056, 1151 | 128 |
| 左から右へドラッグ | 477, 1108 | 1652, 1093 | 209 |

X は右向き、Y は上向きに増える。四隅の値は今回のタップ位置での生座標で、画面端の校正値や座標の有効範囲は未測定。電源投入直後の自発送信、内蔵コントローラの型番、Pico W での動作は未確認。
