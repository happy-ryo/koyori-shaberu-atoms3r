# しゃべる傾き計とおみくじ（ATOM S3R + Koyori-TTS Nano）

[Koyori-TTS Nano](https://koyori.yosbase.dev/) を使った、マイコン単体で動く日本語おしゃべりのサンプルです。
音声合成はすべて ATOM S3R の中で行い、サーバーにはつなぎません。

決まった録音を流すのではなく、**その場の数字を文に組み立てて話す**のが見どころです。

| 操作 | 動き |
| --- | --- |
| ボタンを短く押す | いまの傾きを読み上げる（「かたむきは、12 どです。」「ほぼ、すいへいです。」） |
| 振る | おみくじを引いて読み上げる（画面に「大吉」など） |
| USB シリアルでかなの 1 行を送る | その文を読み上げる |

## 必要なもの

- M5Stack ATOMS3R AI Chatbot キット（ATOM S3R + Atomic Echo Base）
- データ通信ができる USB-C ケーブル（ATOM S3R 本体側の端子に挿す）
- [PlatformIO](https://platformio.org/install)

## 書き込み

書き込むと、本体に入っているファームウェアは置き換わります。

```sh
git clone https://github.com/happy-ryo/koyori-shaberu-atoms3r.git
cd koyori-shaberu-atoms3r
pio run -t upload
```

PC から機器が見えないときは、本体横のリセットボタンを緑に光るまで約 2 秒長押しすると書き込みモードに入ります。
書き込みモードから書いたあとは、リセットボタンを 1 回押して起動します。

初回のビルドで、Koyori-TTS Nano（音声合成エンジンと音声モデル）を版を固定して取得します。

## USB シリアルから話させる

115200 bps、UTF-8、改行で 1 行を送ります。漢字はかなに直してください。1 行は休止込みで 64 音素までです。

```text
こんにちは。
きょうは12がつ20にちです。
/terms
```

応答は `OK <読み> mic_rms=<数値>` です。`mic_rms` は、再生中に Echo Base のマイクが拾った音の大きさで、
音が実際に出たかを耳を使わずに確かめるための値です（無音のときは 100 前後、話しているときは数百）。
`/imu` を送ると、加速度の値を出し続けます（もう一度送ると止まります）。

## 調整するところ

- **音の大きさ**: `src/main.cpp` の ES8311 レジスタ `0x32`（`0xBF` = 0 dB）。
- **振ったとみなす強さ**: `src/main.cpp` の `g > 2.2f`（単位は G）。

## 音の出し方について

Koyori-TTS Nano の公式デモは M5Unified の `M5.Speaker`（`atomic_echo` 設定）で音を出しますが、
手元の機体ではその経路で音が出ませんでした（ES8311 と PI4IOE のレジスタは正しく書かれていました）。
このサンプルは ES8311 を I2C で直接設定し、Arduino の `ESP_I2S` で 24 kHz・16 ビットを書き込みます。
M5Unified は画面・ボタン・加速度センサーにだけ使います。

## 声の利用条件とクレジット

音声合成：Koyori-TTS Nano（開発：yossy）／話者：つくよみちゃん

このサンプルが出す声には、Koyori-TTS Nano の音声利用条件が適用されます。使う前に必ず読んでください。

- [Koyori-TTS Nano の音声利用条件](https://github.com/yossy79/Koyori-TTS-Nano/blob/main/NOTICE.md)
- [Koyori Model License 1.0](https://github.com/yossy79/Koyori-TTS-Nano/blob/main/models/LICENSE.md)
- [つくよみちゃんコーパス](https://tyc.rei-yumesaki.net/material/corpus/)（CV. 夢前黎）

要点（正本は上のリンク先です）:

- 出した声を、人を批判・攻撃する目的、特定の政治的立場・宗教・思想への賛同や反対の呼びかけ、
  刺激の強い表現のゾーニングなしの公開、他者に二次利用を許す形での公開に使うことは禁止されています。
- 声の入った動画や音声作品を公開するときは、ソフト名・開発者名・話者名を見える場所に書きます。
- 本プロジェクトは、Koyori-TTS Nano とも、つくよみちゃんとも無関係の非公式なサンプルです。

機器は起動時に利用条件の全文を USB シリアルへ出します。`/terms` で再表示できます。

このリポジトリには、音声合成エンジン・音声モデル・書き込み済みのファームウェアを含めていません。
ビルドしたファームウェアには音声モデルが入るので、配るときは Koyori Model License 1.0 の再配布条件に従ってください。

## ライセンス

このリポジトリのコードは [Apache-2.0](LICENSE) です。`src/main.cpp` は Koyori-TTS Nano の
`SerialEcho` 例（Apache-2.0）を元に改変しています（[NOTICE](NOTICE)）。
