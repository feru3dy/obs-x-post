#pragma once

#include <QWidget>

class QLineEdit;
class QPlainTextEdit;
class QCheckBox;
class QSpinBox;
class QLabel;

class XPostDock : public QWidget {
	Q_OBJECT

public:
	explicit XPostDock(QWidget *parent = nullptr);
	~XPostDock() override;

	void onStreamingStarted();
	void saveConfig();

public slots:
	void openPost();
	void copyText();

private slots:
	void refreshPreview();

private:
	QString buildText() const;
	void loadConfig();

	QPlainTextEdit *titleEdit;
	QLineEdit *youtubeEdit;
	QLineEdit *twitchEdit;
	QPlainTextEdit *templateEdit;
	QPlainTextEdit *preview;
	QLabel *countLabel;
	QLabel *statusLabel;
	QCheckBox *autoOpenCheck;
	QSpinBox *delaySpin;
	bool loading = false;
};
