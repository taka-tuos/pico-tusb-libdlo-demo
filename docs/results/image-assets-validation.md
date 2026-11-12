# 描画デモ用画像素材の変換・検証結果

## 対象と条件

2026-11-12、提供された `_images/` の4枚を対象に、
[画像素材の仕様・再生成手順](../image-assets.md)に従って128×128のRGB565タイルを作成した。
素材と変換処理のコミットは `96c2c9c`。
Python 3.12 / ImageMagick 6.9.12-98を使用。描画デモへの組込み前の素材準備。

## 実際に確認したこと

- 元画像はそのまま保存。CPU写真は960×1280から下側960×960（x=0, y=320）を使用。
- RGB565から展開した256×256アトラスを目視し、4枚の構図とCPU写真の下寄せを確認。
- 生成C配列の全65,536画素を読み戻し、各PNGのRGB値とRGB565展開値が一致することを確認。
- 同じ環境で再生成し、生成物すべてのSHA-256が変わらないことを確認。
- `cc -std=c11 -Wall -Wextra -Werror -c assets/tiles/demo_tiles.c` が成功。
  オブジェクトの読み取り専用データは131,072 bytes、data/bssは0 bytes。
- 指定の `cmake -S . -B build-host -DDEMO_HOST_ONLY=ON`、
  `cmake --build build-host`、`ctest --test-dir build-host --output-on-failure` が成功（既存の2テスト）。
  このCTestは画像配列の検証ではなく、既存描画・USB記述子コードの回帰確認。

## 未確認事項

画像配列は現行の描画処理に未接続。今回ARMファームウェアはビルドしていない。
Picoでのフラッシュ配置、DisplayLinkへの画像転送、色順・実機表示、スクロール、処理速度、
Wi-Fi併用は未確認。アトラスPNGは配置と画素の見本で、USB描画の動作保証ではない。

[画像素材の手順](../image-assets.md) · [描画デモ計画](../rendering-demo-plan.md) · [結果の目次](README.md)
