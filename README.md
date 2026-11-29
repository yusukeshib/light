# light

Seeed Studio XIAO ESP32C3 と WS2815 LED テープを使う電子工作。
現在のプログラムは USB だけで動き、LED データ線に使う予定の D2（GPIO4）を
2 秒ごとに HIGH（約 3.3V）/ LOW（0V）へ切り替えます。テスターで D2 の
はんだ付けと出力を確認するためのもので、LED テープはまだ点灯しません。
D2 にはテスター以外を接続しないでください。

## 開発環境

macOS（Apple Silicon / Intel）、または Linux x86_64。Python 3.9 以上、
`make`、初回ダウンロード用のインターネット接続が必要です。
初回の ESP32 ツール取得には数 GB の空き容量と時間が必要です。

```sh
cd ~/projects/light
make setup
make doctor
make ports
make build
```

ポートの誤選択を防ぐロジックは `make test` で検証できます（実機不要）。

`make setup` は `toolchain.lock.json` のバージョンで環境を準備します。

| 対象 | 固定バージョン |
| --- | --- |
| Arduino CLI | 1.6.0 |
| Espressif Arduino ESP32 core | 3.3.13 |
| Adafruit NeoPixel | 1.15.6 |

CLI は公式リリースを SHA-256 検証して `.arduino/bin/` へ取得します。
Homebrew の CLI は変更しません。コア・ライブラリ・設定も `.arduino/` 内に
分離し、通常の Arduino IDE 環境と混ざらないようにします。
NeoPixel は次の LED 制御段階に備えた依存です。現在の USB テストでは使いません。

## 実機へ書き込む

XIAO をデータ通信対応の USB ケーブルでパソコンにつなぎます。
この段階は USB 以外の配線を外して行います。

```sh
make upload
make monitor
# Ctrl-C でログ表示を終了
```

`make upload` は毎回コンパイルし、接続した基板の既存プログラムを上書きします。
`make setup` と `make build` は書き込みません。
モニターには `light: D2 HIGH (about 3.3V), uptime=... ms` と
`light: D2 LOW (0V), uptime=... ms` が 2 秒ごとに交互に出る想定です。
テスターを直流電圧（`V⎓`）にし、黒を GND、赤を D2 に当てると、
表示に合わせて約 3.3V と 0V が切り替わります。
自動レンジのテスターでは 3.3V が短くしか見えないことがあります。その場合は
`light.ino` の `kHoldHigh` を `true` にして書き込むと、D2 を HIGH に固定できます。

USB の VID/PID が `303A:1001` のポートが1つだけなら自動選択します。
この ID は他の Espressif 基板でも使われるため、対象の XIAO だけをつないでください。
複数台ある場合や異なるポートの場合は明示します。

```sh
make ports
make upload PORT=/dev/cu.usbmodem1101
make monitor PORT=/dev/cu.usbmodem1101
```

ポート名はパソコンや接続状態で変わります。Linux では通常 `/dev/ttyACM0` などです。
Linux のシリアルデバイスのアクセス権は OS 側で準備してください。
USB CDC、CPU、フラッシュ、パーティション、書き込み速度は lock ファイルの
`fqbn` に固定しています。USB CDC の `default` は、このコアでは有効を意味します。

## 再現の範囲

同じソース、依存のバージョン、基板設定でビルドする構成です。
異なる OS や絶対パスでのバイナリ完全一致を保証するものではありません。
Python / make / OS 自体は固定していません。公式配布元が利用できることも必要です。
ライブラリを増やす際は依存ライブラリも lock ファイルに明示してください。
コアや CLI を更新する際はバージョンと必要なハッシュを変更し、`.arduino/` を
作り直してビルドを検証します。`make clean` は `build/` だけを削除します。

## ハードウェアの予定

- XIAO ESP32C3：USB テスト後、5V の外部給電へ移行。
- WS2815：12V 電源で駆動。長さ 2m。実物の密度・LED 数は配線時に確認。
- SN74AHCT125N：ESP32 の 3.3V データ信号を 5V に変換。
- 12V → 5V コンバーター：XIAO とレベルシフター用。
- 1N5819：XIAO の外部5V給電経路に使用。

実物の配線表は、端子・ピンヘッダーのはんだ付けを確認してから追加します。
12V を XIAO に直接接続しないこと。LED の電源電流はブレッドボードを通しません。

## 公式資料

- [Arduino CLI](https://docs.arduino.cc/arduino-cli/getting-started)
- [ESP32 Arduino core](https://github.com/espressif/arduino-esp32)
- [XIAO ESP32C3](https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/)
- [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel)
