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
[Releases](../../releases) から最新版をダウンロードします。

### かんたん（セットアップ）
1. `obs-x-post-<バージョン>-windows-x64-setup.exe` をダウンロードしてダブルクリック
2. 「Windows によって PC が保護されました」と出たら「詳細情報」→「実行」
   （電子署名が無いため出ます）
3. 管理者の許可は「はい」→「OBS に X 投稿パネルを導入します」で「OK」
4. OBS を起動 → 「X 投稿」パネルが出ます（出ない時はメニュー「ドック」→「X 投稿」）

もう一度実行すると「上書きして入れ直す」か「アンインストール」を選べます。
Windows の「設定 → アプリ」からもアンインストールできます。

### 手動（「スマート アプリ コントロール」でセットアップが止められた時）
1. OBS を閉じる
2. `obs-x-post-<バージョン>-windows-x64.zip` をダウンロード
3. ZIP を右クリック →「プロパティ」→「許可する」にチェック →「OK」してから展開
4. 中の `obs-x-post` フォルダを `C:\ProgramData\obs-studio\plugins\` にコピー
   （`plugins` フォルダが無ければ作る。`…\plugins\obs-x-post\bin\64bit\obs-x-post.dll` になれば OK）
5. OBS を起動 → メニュー「ドック」→「X 投稿」

アンインストールは `C:\ProgramData\obs-studio\plugins\obs-x-post` を消すだけです。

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
