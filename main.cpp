#include "MainWindow.h"
#include <QApplication>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("shapes.db");
    bool ok = db.open();
    if (ok) {
        QSqlQuery q;
        ok = q.exec("CREATE TABLE IF NOT EXISTS shapes ("
                    "id INTEGER PRIMARY KEY AUTOINCREMENT, type TEXT, links TEXT, "
                    "type_count INTEGER, width INTEGER, height INTEGER, sides INTEGER, "
                    "x REAL, y REAL)");
    }
    if (!ok) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось открыть базу shapes.db");
        return 1;
    }

    MainWindow window;
    window.show();
    return app.exec();
}
