# 調査・検証結果の目次

- [FDX1521T の RS-232C タッチ通信の初期調査](fdx1521t-rs232-investigation.md) — EIZO・GeneralTouch の資料、Linux PC で実測したボーレート、フレーム形式、座標
- [Pico W汎用基板のリソース・周辺機器・音源の調査](pico-w-expansion-resources.md) — 現行デモのFlash・RAM、Wii入力・SD・CAN・RS-232のピン候補、I²Sと外付け音源の比較
- [元 libdlo・DL-1xx の透過機能と未解明命令の調査](displaylink-transparency-investigation.md)：Sビットの処理、モード表35個の復号、未知opcode・色モード・実機探索の候補
- [USB-RGB/D 接続失敗の調査・修正結果](usb-rgb-d-claim.md)：USB 記述子解析の互換修正、ビルド確認、ユーザーによる実機表示確認と未確認事項
- [初期実装・RGB565設定の検証結果](initial-validation.md)：ホスト描画テスト、ARM ビルド、RGB565 設定、実機未確認事項
- [画面外 blit・ダブルバッファリングの調査](offscreen-blit-investigation.md)：既存 API、メモリ配置、転送量の見積もり、実機未確認事項
- [ポリゴン・タイルスクロールデモの実現性調査](rendering-demo-feasibility.md)：走査線 fill、背景キャッシュ、合成コスト、推奨する初期仕様
- [タイル blit 技術実証の方針更新](tile-blit-demo-policy.md)：背景最適化を採用しない構成と転送量の再見積もり
- [モデル候補・タイル寸法の検討](model-and-tile-options.md)：市松球・Suzanne・Teapot 等の候補と128×128タイルの見積もり

- [描画デモ用画像素材の変換・検証結果](image-assets-validation.md)：下寄せ切り出し、RGB565データとPNGの一致、再生成・コンパイル確認
- [背景スクロールの実装・検証結果](background-scroll-validation.md)：画像タイルの組込み、画素テスト、ARMビルド、実機未確認事項

- [16dotフォント・libdloコマンド数表示の検証結果](frame-stats-16dot-validation.md)：アトラス拡大、プロトコルコマンド計数、時間平均、ホスト・ARMビルド

- [FPS・フレーム時間表示の検証結果](frame-stats-validation.md)：biteのRGB565グリフアトラス・Blit、計測区間、ホストテスト、ARMビルド

- [回転立方体の実装・検証結果](cube-validation.md)：6色の透視投影、裏面除去・Zソート・走査線fill、ホストテスト、ARMビルド

このフォルダには実施した調査・検証の条件、結果、考察、未確認事項を記録します。計画は `docs/` 側の別文書に置き、対応する計画があれば結果文書からリンクします。

[ドキュメント目次](../README.md)
