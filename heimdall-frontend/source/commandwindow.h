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

#ifndef HEIMDALL_FRONTEND_COMMANDWINDOW_H
#define HEIMDALL_FRONTEND_COMMANDWINDOW_H

#include <QMainWindow>
#include <QProcess>

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

class CommandWindow : public QMainWindow
{
public:
	explicit CommandWindow(QWidget *parent = nullptr);

private:
	void UpdateCommandPreview();
	void UpdateActionHelp();
	void RunCommand();

	QString heimdallExecutable;
	QString actionHelp;
	QComboBox *actionSelector;
	QLineEdit *argumentInput;
	QLabel *commandPreview;
	QPlainTextEdit *helpDisplay;
	QPlainTextEdit *commandOutput;
	QPushButton *runButton;
	QProcess heimdallProcess;
};

#endif
