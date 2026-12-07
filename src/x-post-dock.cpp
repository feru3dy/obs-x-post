#include "x-post-dock.hpp"

#include <obs-module.h>
#include <util/platform.h>

#include <QCheckBox>
#include <QClipboard>
#include <QDesktopServices>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QSpinBox>
#include <QTime>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

static const char *DEFAULT_TEMPLATE = "🔴配信開始！\n{title}\n\n▶ YouTube\n{youtube}\n▶ Twitch\n{twitch}";

// X の数え方に近い文字数（URL は 23、日本語や絵文字は 2、英数字は 1）
static int countXChars(const QString &text)
{
	static const QRegularExpression urlRe(QStringLiteral("https?://\\S+"));
	QString rest = text;
	int count = 0;
	auto it = urlRe.globalMatch(text);
	while (it.hasNext()) {
		auto m = it.next();
		count += 23;
		rest.replace(m.captured(0), QString());
	}
	const auto ucs4 = rest.toUcs4();
	for (uint c : ucs4) {
		bool light = (c <= 0x10FF) || (c >= 0x2000 && c <= 0x200D) || (c >= 0x2010 && c <= 0x201F) ||
			     (c >= 0x2032 && c <= 0x2037);
		count += light ? 1 : 2;
	}
	return count;
}

static QPlainTextEdit *makeTextBox(int lines)
{
	auto *e = new QPlainTextEdit;
	QFontMetrics fm(e->font());
	e->setFixedHeight(fm.lineSpacing() * lines + 12);
	return e;
}

XPostDock::XPostDock(QWidget *parent) : QWidget(parent)
{
	titleEdit = makeTextBox(2);
	titleEdit->setPlaceholderText(QStringLiteral("今日の配信タイトル"));
	youtubeEdit = new QLineEdit;
	youtubeEdit->setPlaceholderText(QStringLiteral("https://www.youtube.com/@ハンドル名/live"));
	twitchEdit = new QLineEdit;
	twitchEdit->setPlaceholderText(QStringLiteral("https://www.twitch.tv/ユーザー名"));
	templateEdit = makeTextBox(5);
	preview = makeTextBox(6);
	preview->setReadOnly(true);
	countLabel = new QLabel;
	statusLabel = new QLabel;
	statusLabel->setStyleSheet(QStringLiteral("color: gray;"));
	autoOpenCheck = new QCheckBox(QStringLiteral("配信開始時に自動で開く"));
	delaySpin = new QSpinBox;
	delaySpin->setRange(0, 120);
	delaySpin->setSuffix(QStringLiteral(" 秒後"));

	auto *postBtn = new QPushButton(QStringLiteral("X で投稿"));
	postBtn->setMinimumHeight(32);
	auto *copyBtn = new QPushButton(QStringLiteral("コピー"));
	copyBtn->setMinimumHeight(32);

	auto *form = new QFormLayout;
	form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
	form->addRow(QStringLiteral("タイトル"), titleEdit);
	form->addRow(QStringLiteral("YouTube"), youtubeEdit);
	form->addRow(QStringLiteral("Twitch"), twitchEdit);
	form->addRow(QStringLiteral("ひな形"), templateEdit);

	auto *autoRow = new QHBoxLayout;
	autoRow->addWidget(autoOpenCheck);
	autoRow->addWidget(delaySpin);
	autoRow->addStretch();

	auto *btnRow = new QHBoxLayout;
	btnRow->addWidget(postBtn, 2);
	btnRow->addWidget(copyBtn, 1);

	auto *previewHead = new QHBoxLayout;
	previewHead->addWidget(new QLabel(QStringLiteral("プレビュー")));
	previewHead->addStretch();
	previewHead->addWidget(countLabel);

	auto *root = new QVBoxLayout(this);
	root->addLayout(form);
	root->addLayout(previewHead);
	root->addWidget(preview);
	root->addLayout(autoRow);
	root->addLayout(btnRow);
	root->addWidget(statusLabel);

	root->addStretch();

	connect(postBtn, &QPushButton::clicked, this, &XPostDock::openPost);
	connect(copyBtn, &QPushButton::clicked, this, &XPostDock::copyText);
	for (auto *e : {titleEdit, templateEdit})
		connect(e, &QPlainTextEdit::textChanged, this, &XPostDock::refreshPreview);
	for (auto *e : {youtubeEdit, twitchEdit})
		connect(e, &QLineEdit::textChanged, this, &XPostDock::refreshPreview);
	connect(autoOpenCheck, &QCheckBox::toggled, this, &XPostDock::saveConfig);
	connect(delaySpin, &QSpinBox::valueChanged, this, &XPostDock::saveConfig);

	loadConfig();
	refreshPreview();
}

XPostDock::~XPostDock() {}

QString XPostDock::buildText() const
{
	QString t = templateEdit->toPlainText();
	if (t.trimmed().isEmpty())
		t = QString::fromUtf8(DEFAULT_TEMPLATE);
	t.replace(QStringLiteral("{title}"), titleEdit->toPlainText().trimmed());
	t.replace(QStringLiteral("{youtube}"), youtubeEdit->text().trimmed());
	t.replace(QStringLiteral("{twitch}"), twitchEdit->text().trimmed());
	t.remove(QChar('\r'));
	return t;
}

void XPostDock::refreshPreview()
{
	const QString text = buildText();
	preview->setPlainText(text);
	const int n = countXChars(text);
	countLabel->setText(QStringLiteral("%1 / 280").arg(n));
	countLabel->setStyleSheet(n > 280 ? QStringLiteral("color: #e05050;") : QString());
	saveConfig();
}

void XPostDock::copyText()
{
	QGuiApplication::clipboard()->setText(buildText());
	statusLabel->setText(QStringLiteral("%1 コピーしました").arg(QTime::currentTime().toString("HH:mm")));
}

void XPostDock::openPost()
{
	const QString text = buildText();
	QGuiApplication::clipboard()->setText(text);
	QByteArray url = "https://x.com/intent/post?text=" + QUrl::toPercentEncoding(text);
	QDesktopServices::openUrl(QUrl::fromEncoded(url));
	statusLabel->setText(
		QStringLiteral("%1 投稿画面を開きました（コピー済み）").arg(QTime::currentTime().toString("HH:mm")));
}

void XPostDock::onStreamingStarted()
{
	if (!autoOpenCheck->isChecked())
		return;
	const int sec = delaySpin->value();
	statusLabel->setText(QStringLiteral("配信開始を検知 → %1 秒後に開きます").arg(sec));
	QTimer::singleShot(sec * 1000, this, &XPostDock::openPost);
}

static char *configPath()
{
	return obs_module_config_path("config.json");
}

void XPostDock::loadConfig()
{
	loading = true;
	char *path = configPath();
	obs_data_t *d = obs_data_create_from_json_file_safe(path, "bak");
	bfree(path);
	if (!d)
		d = obs_data_create();
	obs_data_set_default_string(d, "template", DEFAULT_TEMPLATE);
	obs_data_set_default_bool(d, "auto_open", true);
	obs_data_set_default_int(d, "delay", 3);

	titleEdit->setPlainText(QString::fromUtf8(obs_data_get_string(d, "title")));
	youtubeEdit->setText(QString::fromUtf8(obs_data_get_string(d, "youtube_url")));
	twitchEdit->setText(QString::fromUtf8(obs_data_get_string(d, "twitch_url")));
	templateEdit->setPlainText(QString::fromUtf8(obs_data_get_string(d, "template")));
	autoOpenCheck->setChecked(obs_data_get_bool(d, "auto_open"));
	delaySpin->setValue((int)obs_data_get_int(d, "delay"));
	obs_data_release(d);
	loading = false;
}

void XPostDock::saveConfig()
{
	if (loading)
		return;
	char *dir = obs_module_config_path("");
	os_mkdirs(dir);
	bfree(dir);

	obs_data_t *d = obs_data_create();
	obs_data_set_string(d, "title", titleEdit->toPlainText().toUtf8().constData());
	obs_data_set_string(d, "youtube_url", youtubeEdit->text().toUtf8().constData());
	obs_data_set_string(d, "twitch_url", twitchEdit->text().toUtf8().constData());
	obs_data_set_string(d, "template", templateEdit->toPlainText().toUtf8().constData());
	obs_data_set_bool(d, "auto_open", autoOpenCheck->isChecked());
	obs_data_set_int(d, "delay", delaySpin->value());
	char *path = configPath();
	obs_data_save_json_safe(d, path, "tmp", "bak");
	bfree(path);
	obs_data_release(d);
}
