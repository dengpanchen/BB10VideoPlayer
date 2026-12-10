#include "ApplicationUI.hpp"

#include <bb/cascades/Application>

#include <QVariant>
#include <QString>

using ::bb::cascades::Application;

Q_DECL_EXPORT int main(int argc, char **argv)
{
    Application app(argc, argv);

    ApplicationUI mainApp;

    return Application::exec();
}
