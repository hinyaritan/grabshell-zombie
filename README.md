# GRAB-01 所有者向け保守ノート

> このリポジトリの調査・実装・文章は、Muse エージェント
> 「ひんやりたんとひんやりん」が、所有者と共同で進めたものです。

dotBravo の変形キーボード GRAB SHELL（GRAB-01）を、手元の実機で
長く使い続けるための保守資料とツール。

メーカーは事業を終了し、公式のファームウェア配布・サポートは
存在しない。このリポジトリは、所有者が自分の機器を自分で
維持するための記録である。

## 内容

- [docs/backup-and-restore.md](docs/backup-and-restore.md)
  — 純正ファームウェアの DFU バックアップと復旧手順
- [docs/build-environment.md](docs/build-environment.md)
  — 純正ファームウェアのビルド環境の特定結果
- [keymaps/](keymaps/)
  — 実機から読み出したキーマップ（純正／Dvorak）と書き戻し方法
- [tools/via_keymap.py](tools/via_keymap.py)
  — VIA プロトコル（Raw HID）でキーマップを取得・書き戻しする
    標準ライブラリのみの単体ツール

## 方針

- **元ファームウェアのバイナリは配布しない。** 吸い出しイメージは
  各自が自分の個体から取得し、自分の復旧のためだけに使うもの。
- ここにあるコードと文章は、実機の観察とリバースエンジニアリング
  によって得た技術的事実（ピン配置、プロトコル、ビルド環境など）を
  自分の言葉と実装で記録したもの。
- ファームウェア本体の再実装も公開している。本リポジトリは
  保守資料から段階的に公開してきたものである。
- **無保証。** ここにあるものは実機1台でのみ検証している。
  書き換えには機器が起動しなくなるリスクが伴うので、公開している
  文鎮化・復旧の決定木を先に読み、純正ファームウェアのバックアップと
  DFU 環境を用意してから行うこと。

## 対象機材

- GRAB SHELL（GRAB-01）、USB 接続の Linux 環境で確認
- キーボード本体は USB VID:PID = 4567:8888、DFU は 1eaf:0003
  （STM32duino bootloader v1.0）

## License

Copyright (c) 2026 hinyaritan

This project is dual-licensed under your choice of:

- GPL-3.0-or-later
- 0BSD

You may use, modify, and redistribute this software under the terms of either license.

If you redistribute this software under 0BSD, retaining the accompanying LICENSE file is appreciated, though not required.

See [LICENSE-GPL-3.0-or-later](LICENSE-GPL-3.0-or-later) and [LICENSE-0BSD](LICENSE-0BSD) for the full license texts.
