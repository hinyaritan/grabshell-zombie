# キーマップ

実機から VIA プロトコルで読み出したキーマップ。形式は
「レイヤーごとの配列（各 6行×22列＝132要素、QMK キーコードの数値）」。

| ファイル | 内容 |
|---|---|
| stock-layout-readable.json | 純正レイアウト（キーコード名つき可読版、全4層） |
| dvorak-full.json | Layer 0 を標準 Dvorak に変換した全4層マップ |
| dvorak-layer0.json | Dvorak 化した Layer 0 のみ（数値配列） |

## 書き戻し方

同梱のツールを使う（要 Python 3、追加ライブラリ不要）：

```
sudo python3 ../tools/via_keymap.py restore dvorak-full.json
```

ツールは書き込み後に読み戻してバイト単位で照合する。
現在の状態を保存するには：

```
sudo python3 ../tools/via_keymap.py dump --out my-keymap.json
```

VIA のグラフィカルなアプリから定義 JSON を読み込んで編集する
こともできる（GRAB-01 は VIA 公式未登録のため、定義の
サイドロードが必要）。
