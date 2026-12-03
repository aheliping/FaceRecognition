#ifndef EDITPRO_H
#define EDITPRO_H

#include <QDialog>
#include <QSqlDatabase>

namespace Ui {
class Editpro;
}

class Editpro : public QDialog
{
    Q_OBJECT

public:
    explicit Editpro(QWidget *parent = nullptr);
    ~Editpro();

private slots:
    void on_pushButton_yes_clicked();

    void on_pushButton_cancel_clicked();

private:
    Ui::Editpro *ui;
    QSqlDatabase database;
};

#endif // EDITPRO_H
