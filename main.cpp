#include <QApplication>
#include <QDir>
#include <QFile>
#include <QMessageBox>
#include "widget.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    const QStringList args = app.arguments();
    if (args.size() > 1) {
        if (!QDir::setCurrent(args.at(1))) {
            QMessageBox::critical(nullptr, "Manchester Baby",
                                  "Cannot open working directory: " + args.at(1));
            return 1;
        }
    } else if (!QFile::exists("assemble.txt")) {
        // Seed the default working directory once. Never replace an edited source.
        QFile sample(":/examples/assemble.txt");
        QFile input("assemble.txt");
        if (!sample.open(QIODevice::ReadOnly) || !input.open(QIODevice::WriteOnly | QIODevice::NewOnly)
            || input.write(sample.readAll()) != sample.size() || !input.flush()) {
            QMessageBox::critical(nullptr, "Manchester Baby",
                                  "Cannot create assemble.txt in " + QDir::currentPath() +
                                  "\nChoose a writable working directory.");
            return 1;
        }
    }

    ManchesterBaby baby;
    Widget gui(&baby);
    gui.mainWindow.show();
    return app.exec();
}
