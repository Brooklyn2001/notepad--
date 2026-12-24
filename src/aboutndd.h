#pragma once

#include <QDialog>
#include "ui_aboutndd.h"

class AboutNdd : public QDialog
{
	Q_OBJECT

public:
	AboutNdd(QWidget *parent = nullptr);
	~AboutNdd();

	void appendText(QString text);

private:
	Ui::AboutNddClass ui;
};
