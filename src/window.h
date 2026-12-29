#pragma once
#include "controller.h"
#include "style.h"
#include <QSqlQueryModel>
#include <QtCharts/QChartView>
class Window : public QWidget {
    Store &db;
    Controller &control;
    QStackedWidget *pages = new QStackedWidget;
    QLabel *badge, *alert, *summary, *clockLabel, *feedback, *nextMeal;
    QLabel *metric[4];
    QProgressBar *level;
    QComboBox *petBox, *filter;
    QSpinBox *grams;
    QPushButton *feedNow;
    QPlainTextEdit *log;
    QChartView *trend, *week;
    QTableView *pets, *plans, *history, *recent;
    void dashboard();
    void registry();
    void records();
    void diagnostics();
    void showState();
    void refresh();
    void populate();
    void editPet(int id);
    void editPlan(int id);
    void drawTrend();
    void drawWeek();
    QVBoxLayout *page();
    QTableView *table(QBoxLayout *layout);
    void query(QTableView *, QString sql, QVariantList args = {});
    int selected(QTableView *);

public:
    Window(Store &, Controller &);
};
