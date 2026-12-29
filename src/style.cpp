#include "style.h"
namespace UiKit {
QLabel *label(QString text, QString style) {
    auto l = new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setObjectName(style);
    return l;
}
QPushButton *button(QString text, QString style) {
    auto b = new QPushButton(text);
    b->setObjectName(style);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
QVBoxLayout *card(QLayout *parent) {
    auto f = new QFrame;
    f->setObjectName("card");
    parent->addWidget(f);
    auto l = new QVBoxLayout(f);
    l->setContentsMargins(20, 16, 20, 16);
    l->setSpacing(10);
    return l;
}
QHBoxLayout *row(QBoxLayout *parent) {
    auto r = new QHBoxLayout;
    r->setSpacing(12);
    parent->addLayout(r);
    return r;
}
QPixmap mascot() {
    QPixmap pm(300, 220);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(2, 2);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffe0ad"));
    p.drawEllipse(25, 8, 98, 98);
    auto ink = QColor("#493832");
    p.setPen(QPen(ink, 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(QColor("#ffaa53"));
    QPainterPath head;
    head.moveTo(34, 45);
    head.lineTo(33, 13);
    head.quadTo(34, 6, 57, 27);
    head.quadTo(72, 23, 86, 27);
    head.quadTo(108, 5, 110, 13);
    head.lineTo(109, 45);
    head.cubicTo(139, 106, 4, 106, 34, 45);
    p.drawPath(head);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#fff5da"));
    p.drawEllipse(43, 49, 57, 35);
    p.setPen(QPen(ink, 3, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(53, 48, 53, 53);
    p.drawLine(90, 48, 90, 53);
    p.drawLine(69, 56, 74, 56);
    p.drawLine(72, 56, 72, 60);
    p.drawArc(61, 54, 11, 10, 180 * 16, 180 * 16);
    p.drawArc(72, 54, 11, 10, 180 * 16, 180 * 16);
    p.drawLine(36, 59, 18, 56);
    p.drawLine(37, 65, 21, 69);
    p.drawLine(106, 59, 124, 56);
    p.drawLine(105, 65, 122, 69);
    p.setPen(QPen(QColor("#d97739"), 4, Qt::SolidLine, Qt::RoundCap));
    for (int i : {64, 72, 80})
        p.drawLine(i, 29, i, i == 72 ? 38 : 34);
    p.setPen(QPen(ink, 3));
    p.setBrush(QColor("#66d7b4"));
    p.drawRoundedRect(33, 77, 78, 23, 10, 10);
    p.setBrush(Qt::white);
    p.drawEllipse(67, 84, 9, 9);
    return pm;
}
void apply() {
    qApp->setStyle("Fusion");
    qApp->setPalette(qApp->style()->standardPalette());
    qApp->setWindowIcon(QIcon(mascot()));
    qApp->setStyleSheet(R"(
 *{font-family:"Microsoft YaHei UI";font-size:14px;color:#203932;}
 QWidget#root,QDialog{background:#f3f6f3;}
 QLabel {background:transparent;}
 QFrame#card {background:white;border:1px solid #e0e8e3;border-radius:16px;}
 QFrame#side{background:#133f37;}
 QLabel#brand{color:#ffffff;font-size:23px;font-weight:bold;}
 QLabel#sideText{color:#accdc2;font-size:13px;}
 QLabel#title{font-size:25px;font-weight:bold;}
 QLabel#heading{font-size:17px;font-weight:bold;}
 QLabel#big{font-family:"Segoe UI";font-size:30px;font-weight:bold;}
 QLabel#muted{color:#637971;font-size:13px;}
 QLabel#ok,QLabel#warn{padding:6px 12px;border-radius:9px;background:#daf5e7;color:#11694d;font-weight:bold;}
 QLabel#warn{color:#9f4616;background:#ffecd4;}
 QPushButton{padding:9px 16px;border:1px solid #d4e2dc;background:white;border-radius:9px;font-weight:600;}
 QPushButton:hover{background:#e5f4ee;}
 QPushButton#main{background:#08795f;color:white;border:none;padding:10px 20px;}
 QPushButton#main:hover{background:#09604e;}
 QPushButton#nav{color:#d2e6dc;border:0px;background:transparent;padding:14px 18px;text-align:left;font-size:15px;}
 QPushButton#nav:hover{background:#245548;}
 QPushButton#nav:checked{background:#c3f4d8;color:#123f32;}
 QPushButton:disabled,QPushButton#main:disabled{background:#e1ebe7;color:#82938c;}
 QLineEdit,QComboBox,QAbstractSpinBox{background:white;border:1px solid #cfded6;border-radius:8px;padding:7px 9px;min-height:21px;selection-background-color:#13765b;}
 QTableView{border:none;background:white;gridline-color:#edf1ee;selection-background-color:#ddf4ea;selection-color:#155c47;outline:0;}
 QHeaderView::section{background:#f0f6f2;color:#50685e;border:0;padding:9px;font-weight:600;}
 QPlainTextEdit{border:none;background:#15372f;color:#defbea;border-radius:12px;padding:12px;font-family:Consolas,"Microsoft YaHei UI";font-size:14px;selection-background-color:#407767;}
 QProgressBar{border:none;background:#e6eee9;border-radius:4px;max-height:8px;}
 QProgressBar::chunk{background:#12a479;border-radius:4px;}
 QCheckBox{spacing:8px;}
 QCheckBox::indicator{width:14px;height:14px;background:white;border:2px solid #78978c;border-radius:4px;}
 QCheckBox::indicator:checked{background:#13a37a;border:2px solid #075f4a;}
 QComboBox QAbstractItemView {background:white;selection-background-color:#daf5e7;selection-color:#143729;}
 QChartView {border:none;background:white;}
 QToolTip{background:#163f35;color:white;}
 )");
}
} // namespace UiKit
