#ifndef EDITINFO_H
#define EDITINFO_H

#include <QDialog>
#include <QSqlDatabase>

namespace Ui {
class Editinfo;
}

class Editinfo : public QDialog
{
    Q_OBJECT

public:
    explicit Editinfo(QWidget *parent = nullptr);
    ~Editinfo();

private slots:
    void on_pushButton_saveedit_clicked();

    void on_pushButton_canceledit_clicked();

private:
    Ui::Editinfo *ui;
    QSqlDatabase sql;
};

#endif // EDITINFO_H
