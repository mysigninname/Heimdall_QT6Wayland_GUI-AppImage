/* Copyright (c) 2010-2017 Benjamin Dobell, Glass Echidna

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.*/

#include "commandwindow.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTextCursor>
#include <QVBoxLayout>
#include <QWidget>

namespace
{
	const char * const heimdallActions[] = {
		"close-pc-screen",
		"detect",
		"download-pit",
		"flash",
		"help",
		"info",
		"print-pit",
		"version"
	};
}

CommandWindow::CommandWindow(QWidget *parent) :
	QMainWindow(parent),
	actionSelector(new QComboBox(this)),
	argumentInput(new QLineEdit(this)),
	commandPreview(new QLabel(this)),
	helpDisplay(new QPlainTextEdit(this)),
	commandOutput(new QPlainTextEdit(this)),
	runButton(new QPushButton(tr("Run command"), this))
{
	setWindowTitle(tr("Heimdall Frontend %1").arg(QCoreApplication::applicationVersion()));
	resize(760, 620);

	heimdallExecutable = QStandardPaths::findExecutable(
		QStringLiteral("heimdall"), QStringList{QCoreApplication::applicationDirPath()});
	if (heimdallExecutable.isEmpty())
		heimdallExecutable = QStandardPaths::findExecutable(QStringLiteral("heimdall"));

	QWidget *central = new QWidget(this);
	QVBoxLayout *layout = new QVBoxLayout(central);
	QLabel *intro = new QLabel(
		tr("Select an original Heimdall action and provide its command-line arguments. "
		   "The selected command is passed directly to the Heimdall executable."),
		central);
	intro->setWordWrap(true);
	layout->addWidget(intro);

	QFormLayout *commandForm = new QFormLayout;
	for (const char *action : heimdallActions)
		actionSelector->addItem(QString::fromLatin1(action));
	argumentInput->setPlaceholderText(tr("For example: --verbose"));
	commandForm->addRow(tr("Action:"), actionSelector);
	commandForm->addRow(tr("Arguments:"), argumentInput);
	layout->addLayout(commandForm);

	commandPreview->setTextInteractionFlags(Qt::TextSelectableByMouse);
	commandPreview->setWordWrap(true);
	layout->addWidget(new QLabel(tr("Command:"), central));
	layout->addWidget(commandPreview);

	helpDisplay->setReadOnly(true);
	helpDisplay->setMaximumHeight(180);
	layout->addWidget(new QLabel(tr("Original Heimdall usage:"), central));
	layout->addWidget(helpDisplay);

	QHBoxLayout *runLayout = new QHBoxLayout;
	runLayout->addStretch();
	runLayout->addWidget(runButton);
	layout->addLayout(runLayout);

	commandOutput->setReadOnly(true);
	layout->addWidget(new QLabel(tr("Output:"), central));
	layout->addWidget(commandOutput, 1);
	setCentralWidget(central);

	heimdallProcess.setProcessChannelMode(QProcess::MergedChannels);
	connect(actionSelector, &QComboBox::currentTextChanged, this, [this]() {
		UpdateActionHelp();
		UpdateCommandPreview();
	});
	connect(argumentInput, &QLineEdit::textChanged, this, [this]() {
		UpdateCommandPreview();
	});
	connect(runButton, &QPushButton::clicked, this, [this]() {
		RunCommand();
	});
	connect(&heimdallProcess, &QProcess::readyRead, this, [this]() {
		commandOutput->moveCursor(QTextCursor::End);
		commandOutput->insertPlainText(QString::fromLocal8Bit(heimdallProcess.readAll()));
		commandOutput->ensureCursorVisible();
	});
	connect(&heimdallProcess,
		QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
		this,
		[this](int exitCode, QProcess::ExitStatus exitStatus) {
			runButton->setEnabled(true);
			statusBar()->showMessage(exitStatus == QProcess::NormalExit
				? tr("Heimdall exited with code %1.").arg(exitCode)
				: tr("Heimdall did not exit normally."));
		});
	connect(&heimdallProcess, &QProcess::errorOccurred, this,
		[this](QProcess::ProcessError error) {
			if (error == QProcess::FailedToStart) {
				runButton->setEnabled(true);
				const QString message = tr("Could not start Heimdall: %1")
					.arg(heimdallProcess.errorString());
				commandOutput->appendPlainText(message);
				statusBar()->showMessage(message);
			}
		});

	if (!heimdallExecutable.isEmpty()) {
		QProcess helpProcess;
		helpProcess.setProcessChannelMode(QProcess::MergedChannels);
		helpProcess.start(heimdallExecutable, QStringList{QStringLiteral("help")});
		if (helpProcess.waitForStarted(3000) && helpProcess.waitForFinished(3000)) {
			actionHelp = QString::fromLocal8Bit(helpProcess.readAll());
			const QRegularExpression actionPattern(
				QStringLiteral("^Action: ([^\\r\\n]+)"),
				QRegularExpression::MultilineOption);
			QRegularExpressionMatchIterator matches = actionPattern.globalMatch(actionHelp);
			QStringList discoveredActions;
			while (matches.hasNext())
				discoveredActions.append(matches.next().captured(1).trimmed());
			if (!discoveredActions.isEmpty()) {
				actionSelector->clear();
				actionSelector->addItems(discoveredActions);
			}
		}
	}

	if (heimdallExecutable.isEmpty()) {
		statusBar()->showMessage(tr("Heimdall was not found next to the GUI or in PATH."));
		commandOutput->setPlainText(
			tr("Unable to locate the Heimdall executable. Place heimdall beside this GUI "
			   "or install it in PATH."));
	}

	UpdateActionHelp();
	UpdateCommandPreview();
}

void CommandWindow::UpdateCommandPreview()
{
	QString command = QStringLiteral("heimdall ") + actionSelector->currentText();
	if (!argumentInput->text().isEmpty())
		command += QStringLiteral(" ") + argumentInput->text();
	commandPreview->setText(command);
}

void CommandWindow::UpdateActionHelp()
{
	const QString selectedAction = QStringLiteral("Action: ") + actionSelector->currentText();
	int start = actionHelp.indexOf(selectedAction);
	if (start < 0) {
		helpDisplay->setPlainText(tr("Usage details are available by running \"heimdall help\"."));
		return;
	}

	int end = actionHelp.indexOf(QStringLiteral("\nAction: "), start + selectedAction.size());
	if (end < 0)
		end = actionHelp.size();
	helpDisplay->setPlainText(actionHelp.mid(start, end - start).trimmed());
}

void CommandWindow::RunCommand()
{
	if (heimdallProcess.state() != QProcess::NotRunning)
		return;

	QStringList arguments;
	arguments << actionSelector->currentText();
	arguments << QProcess::splitCommand(argumentInput->text());
	commandOutput->clear();
	commandOutput->appendPlainText(tr("Running: %1\n").arg(commandPreview->text()));
	runButton->setEnabled(false);
	statusBar()->showMessage(tr("Running Heimdall..."));
	heimdallProcess.start(heimdallExecutable.isEmpty()
		? QStringLiteral("heimdall")
		: heimdallExecutable, arguments);
}
