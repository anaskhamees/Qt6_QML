#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QTranslator>
int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    // QTranslator translator;

    // translator.load(
    //     QLocale("ar"),
    //     "qml",
    //     "_",
    //     ":/qt/qml/Translations/i18n");

    // app.installTranslator(&translator);
    //engine.loadFromModule("hello_translation", "Main");

    engine.load(QUrl("qrc:/qt/qml/hello_translation/Main.qml"));

    return app.exec();
}
