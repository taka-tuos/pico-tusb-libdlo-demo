# 描画デモ用の画像素材

## 目的と出力

`_images/` に用意された4枚から、背景スクロール用の128×128不透明タイルを作る。
元画像は変更せず保存する。背景スクロールデモに組み込んで使う。

| ID / 名前 | 元画像 | 切り出し（左上x, y, 幅, 高さ） | アトラス位置 |
| --- | --- | --- | --- |
| 0 / avatar | `LvKaLRDz_400x400.jpg` | 0, 0, 399, 399 | 左上 (0, 0) |
| 1 / cat_light | `image (19).png` | 0, 0, 512, 512 | 右上 (128, 0) |
| 2 / cat_dark | `image (5).png` | 0, 0, 512, 512 | 左下 (0, 128) |
| 3 / cpu | `bf8a0922b6dbc71a.png` | 0, 320, 960, 960 | 右下 (128, 128) |

縦長のCPU写真は指定どおり下寄せの正方形に切り出す。写真下端の文字も残す。
正方形の3枚は全体を使い、全画像をLanczosで128×128へ縮小する。
sRGBとして処理し、透過部分があれば黒で合成する。
色補正や描き足しは行わず、RGB565へ下位ビットを切り捨てて量子化する。ディザは使わない。
画像そのものはシームレス素材ではないため、繰り返し配置すると画像境界は見える。

## 再生成

Python 3とImageMagick（`magick` または `convert`）が必要。PillowやPico SDKは不要。
プロジェクトのルートで実行する。

```sh
python3 tools/prepare_tiles.py
```

出力は `assets/tiles/` に置く。

- `avatar.png`、`cat_light.png`、`cat_dark.png`、`cpu.png`：RGB565をRGB888へ展開した確認用画像。
- `atlas.png`：同じ画像をID順に2×2配置した256×256の見本。
- `demo_tiles.h` / `demo_tiles.c`：SDK非依存のID定義と `const uint16_t demo_tiles[4][16384]`。
- `manifest.json`：元画像のSHA-256、寸法、切り出し矩形、配置、変換条件。

PNGにはRGB565の色の丸めも反映する。再生成のバイト一致は同じImageMagick環境で確認する。
異なるバージョン間の縮小結果の完全一致は保証しない。

## 描画側で使う形式

C配列は左上原点、上から下、各行は左から右の順。行の余白なし。
画素値は `(R >> 3) << 11 | (G >> 2) << 5 | (B >> 3)`、赤 `0xf800`、緑 `0x07e0`、青 `0x001f`。
配列要素は数値として扱い、バイト列を直接送る場合は転送APIに合わせてバイト順を決める。
RP2040のメモリ上はlittle endian。形式上は libdlo の `dlo_pixfmt_rgb565`（strideは128 **pixels**）に相当する。ただし固定依存のその入力経路には緑の下位ビットが変わる問題があるため、実装では512 bytesの作業行へRGBX8888展開して `dlo_copy_rgbx8888_line()` で転送する。

1枚32,768 bytes、4枚で131,072 bytes（128 KiB）。`const` のままフラッシュに置く想定で、
Pico上に全面の作業バッファや256×256アトラスの複製を作る必要はない。
初期化時にDisplayLink側アトラスへ転送し、毎フレームのblit元にする。
配列は現行CMake・ファームウェアに追加済み。今回の確認範囲は [背景スクロールの検証結果](results/background-scroll-validation.md) を参照。

[検証結果](results/image-assets-validation.md) · [描画デモ計画](rendering-demo-plan.md) · [目次](README.md)
