#include "window.h"
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>
namespace {
void replaceChart(QChartView *view, QChart *chart) {
    chart->setBackgroundRoundness(0);
    chart->setMargins({0, 0, 0, 0});
    chart->layout()->setContentsMargins(0, 0, 0, 0);
    for (auto a : chart->axes()) {
        a->setLineVisible(false);
        a->setGridLineColor(QColor("#e9efeb"));
        a->setLabelsColor(QColor("#5f756a"));
        a->setLabelsFont(QFont("Segoe UI", 9));
    }
    auto old = view->chart();
    view->setChart(chart);
    delete old;
}
} // namespace
void Window::drawTrend() {
    auto chart = new QChart;
    auto t = new QLineSeries;
    auto h = new QLineSeries;
    t->setName("温度 °C");
    h->setName("湿度 %");
    chart->addSeries(t);
    chart->addSeries(h);
    t->setPen(QPen(QColor("#f28d39"), 2.6));
    h->setPen(QPen(QColor("#159979"), 2.6));
    auto samples = db.rows("SELECT stamp,temp,rh FROM samples ORDER BY stamp DESC LIMIT 30");
    std::reverse(samples.begin(), samples.end());
    for (auto r : samples) {
        auto ms = QDateTime::fromString(r[0].toString(), "yyyy-MM-dd HH:mm:ss").toMSecsSinceEpoch();
        t->append(ms, r[1].toDouble());
        h->append(ms, r[2].toInt());
    }
    auto x = new QDateTimeAxis;
    x->setFormat("HH:mm:ss");
    x->setTickCount(4);
    x->setGridLineVisible(false);
    auto now = QDateTime::currentDateTime();
    auto latest = samples.empty() ? now : QDateTime::fromMSecsSinceEpoch(t->at(t->count() - 1).x());
    auto first = samples.empty() ? now : QDateTime::fromMSecsSinceEpoch(t->at(0).x());
    x->setRange(qMin(latest.addSecs(-8), first), latest);
    auto y = new QValueAxis;
    y->setRange(0, 100);
    y->setTickCount(5);
    y->setLabelFormat("%.0f");
    chart->addAxis(x, Qt::AlignBottom);
    chart->addAxis(y, Qt::AlignLeft);
    for (auto series : {t, h}) {
        series->attachAxis(x);
        series->attachAxis(y);
        series->setPointsVisible(samples.size() < 12);
    }
    chart->legend()->setAlignment(Qt::AlignTop);
    chart->legend()->setMarkerShape(QLegend::MarkerShapeCircle);
    replaceChart(trend, chart);
}
void Window::drawWeek() {
    auto chart = new QChart;
    chart->legend()->hide();
    auto bars = new QBarSeries;
    auto set = new QBarSet("克数");
    QStringList days;
    int peak = 0;
    auto pet = filter->currentData().toInt();
    for (int ago = 6; ago >= 0; --ago) {
        auto date = QDate::currentDate().addDays(-ago);
        days << date.toString("MM/dd");
        int sum =
            db.scalar("SELECT sum(grams) FROM feeds WHERE result='成功' AND stamp>=? AND stamp<? "
                      "AND (?=0 OR pet=?)",
                      {date.toString(Qt::ISODate), date.addDays(1).toString(Qt::ISODate), pet, pet})
                .toInt();
        *set << sum;
        peak = qMax(peak, sum);
    }
    set->setColor(QColor("#13a37a"));
    set->setBorderColor(Qt::transparent);
    bars->append(set);
    bars->setLabelsVisible(true);
    bars->setLabelsPosition(QAbstractBarSeries::LabelsOutsideEnd);
    chart->addSeries(bars);
    auto x = new QBarCategoryAxis;
    x->append(days);
    x->setGridLineVisible(false);
    auto y = new QValueAxis;
    y->setRange(0, qMax(100, (peak * 13 / 10 + 39) / 40 * 40));
    y->setLabelFormat("%.0f");
    chart->addAxis(x, Qt::AlignBottom);
    chart->addAxis(y, Qt::AlignLeft);
    bars->attachAxis(x);
    bars->attachAxis(y);
    replaceChart(week, chart);
}
