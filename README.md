# X 投稿パネル（OBS プラグイン）

配信を始めると、タイトルと配信 URL を入れた X（旧 Twitter）の投稿画面を自動で開く OBS Studio のパネル（ドック）です。
投稿ボタンは自分で押します。勝手には投稿しません。

*An OBS Studio dock that opens a pre-filled X (Twitter) post with your stream title and YouTube/Twitch URLs when you start streaming. Japanese UI, Windows only.*

## できること
- 「配信開始」の数秒後に、X の投稿画面をブラウザで自動で開く
- 投稿文はひな形で自由に作れる（`{title}` `{youtube}` `{twitch}` が置き換わる）
- 同じ文をクリップボードにもコピー（Discord などに貼れる）
- X の数え方に近い文字数表示（URL は 23、日本語は 2 文字分）
- 入力した内容は自動で保存

## 動く環境
- Windows 10 / 11（64bit）
- OBS Studio 31 以降（32.2.2 で確認）

## インストール
1. OBS を閉じる
2. [Releases](../../releases) から最新の `obs-x-post-<バージョン>-windows-x64.zip` をダウンロード
3. ZIP を右クリック →「プロパティ」→ 下の「許可する」にチェック →「OK」してから展開
   （ネットから来たファイルの印を外すため）
4. エクスプローラーのアドレス欄に `C:\ProgramData\obs-studio\plugins` と入れて Enter
   （`plugins` フォルダが無ければ `C:\ProgramData\obs-studio` の中に作る）
5. 展開してできた `obs-x-post` フォルダを、その `plugins` フォルダにコピー
   「管理者の権限が必要です」と出たら「続行」
   → `C:\ProgramData\obs-studio\plugins\obs-x-postin4bit\obs-x-post.dll` になっていれば OK
6. OBS を起動 → メニュー「ドック」→「X 投稿」にチェック

### アンインストール
OBS を閉じて `C:\ProgramData\obs-studio\plugins\obs-x-post` フォルダを消すだけです。

## 使い方
1. パネルに入力
   - **タイトル**: その日の配信タイトル
   - **YouTube**: `https://www.youtube.com/@ハンドル名/live`（配信中はその時のライブにつながるので毎回変えなくてよい）
   - **Twitch**: `https://www.twitch.tv/ユーザー名`
   - **ひな形**: 投稿文の形。使わない行は消して OK
2. 「配信開始時に自動で開く」にチェック（最初から入っています）
3. OBS で「配信開始」→ 投稿画面が開く → 投稿ボタンを押す

「X で投稿」ボタンでいつでも手動で開けます。設定は `%APPDATA%\obs-studio\plugin_config\obs-x-post` に保存されます。

## ビルド（開発者向け）
OBS 公式の [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) がもとです。Visual Studio 2022・CMake 3.28 以上・Windows SDK 10.0.22621 が必要です。

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64 --config Release
.\installer\build-installer.ps1 -Configuration Release
```

バージョン番号は `buildspec.json` の `version` です。`1.2.3` の形のタグを push すると、GitHub Actions がビルドして Releases の下書きを作ります。

## ライセンス
GPL-2.0（[LICENSE](LICENSE)）。
X は X Corp. の商標です。このプラグインは X Corp. とは関係ありません。
