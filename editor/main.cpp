#include <QApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QPalette>
#include <QStyle>
#include <QStyleFactory>
#include <Qt>
#include <QtGlobal>
#include <cstdlib>
#include <initializer_list>
#include <map>

#include "world_model/FormatError.h"

#include "EditorConstants.h"
#include "EditorUiConfig.h"
#include "EditorUiConfigReader.h"
#include "EditorWindow.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        const EditorUiConfig uiConfig =
                EditorUiConfigReader::fromResource(editor::kUiConfigResourcePath);

        app.setStyle(QStyleFactory::create(editor::kAppStyle));
        // Paleta fija clara: standardPalette() de Fusion copia el modo oscuro del sistema desde
        // Qt 6.5.
        app.setPalette(QPalette(Qt::white));

        for (const char* path:
             {editor::kStardewFontResourcePath, editor::kPixelOperatorFontResourcePath}) {
            if (QFontDatabase::addApplicationFont(path) < 0) {
                qWarning("No se pudo registrar la fuente %s", path);
            }
        }
        QFont font(editor::kFontFamily);
        font.setPixelSize(editor::kBaseFontPx);
        app.setFont(font);

        QFile qss(editor::kStyleSheetResourcePath);
        if (!qss.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning("No se pudo abrir el recurso %s", editor::kStyleSheetResourcePath);
        } else {
            app.setStyleSheet(QString::fromUtf8(qss.readAll()));
        }

        EditorWindow window(uiConfig, TALLER_SCENARIOS_DIR, TALLER_WORLDS_DIR);
        window.show();
        return app.exec();
    } catch (const worldmodel::FormatError& error) {
        const std::map<worldmodel::FormatErrorKind, const char*> kindTexts{
                {worldmodel::FormatErrorKind::UnreadableInput, "no se pudo leer"},
                {worldmodel::FormatErrorKind::MissingStructure, "falta la clave"},
                {worldmodel::FormatErrorKind::WrongType, "tipo incorrecto en"},
                {worldmodel::FormatErrorKind::InvalidValue, "valor invalido en"},
                {worldmodel::FormatErrorKind::UnwritableOutput, "no se pudo escribir"},
        };
        qCritical("Configuracion de interfaz (%s): %s %s", editor::kUiConfigResourcePath,
                  kindTexts.at(error.kind()), error.what());
        return EXIT_FAILURE;
    }
}
