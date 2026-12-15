// Exercise Qt's real Keys.onPressed route inside an offscreen QQuickView.
// No global keyboard access or desktop events. The editor has no audio sink.
// Nonzero exits distinguish load, conversion and undo failures.
#include <QFileInfo>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QQuickItem>
#include <QQuickView>
int main(int argc, char **argv) {
  QGuiApplication app(argc, argv);
  QQuickView w;
  w.setSource(
      QUrl::fromLocalFile(QFileInfo("PilotEdit.qml").absoluteFilePath()));
  if (w.status() != QQuickView::Ready)
    return 2;
  w.resize(480, 150);
  w.show();
  auto *edit = w.rootObject();
  edit->forceActiveFocus();
  app.processEvents();
  QString raw = QString::fromUtf8("יקךךם ים' שרק טםו");
  for (QChar c : raw) {
    QKeyEvent down(QEvent::KeyPress, c.unicode(), Qt::NoModifier, QString(c));
    QCoreApplication::sendEvent(&w, &down);
    QKeyEvent up(QEvent::KeyRelease, c.unicode(), Qt::NoModifier, QString(c));
    QCoreApplication::sendEvent(&w, &up);
  }
  if (!edit->property("english").toBool())
    return 3;
  if (edit->property("text").toString() != "hello how are you")
    return 3;
  QKeyEvent undo(QEvent::KeyPress, Qt::Key_Z, Qt::ControlModifier);
  QCoreApplication::sendEvent(&w, &undo);
  if (edit->property("text").toString() != raw)
    return 4;
  puts("Verified Hebrew key events, English correction and Ctrl+Z");
}
