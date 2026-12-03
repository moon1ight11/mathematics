#include "SequencesTab.h"
#include "Theme.h"
#include "utils/grid.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <QFont>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QSizePolicy>
#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/integer.hpp>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <string>
#include <unordered_set>
#include <vector>

using boost::multiprecision::cpp_int;

static std::vector<cpp_int> genKbonacci(int count, int k)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    for (int i = 0; i < k && i < count; ++i)
        seq.push_back(1);
    for (int i = k; i < count; ++i)
    {
        cpp_int sum = 0;
        for (int j = 1; j <= k; ++j)
            sum += seq[i - j];
        seq.push_back(sum);
    }
    return seq;
}

static std::vector<cpp_int> genPell(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    if (count >= 1)
        seq.push_back(0);
    if (count >= 2)
        seq.push_back(1);
    for (int i = 2; i < count; ++i)
        seq.push_back(2 * seq[i - 1] + seq[i - 2]);
    return seq;
}

static std::vector<cpp_int> genJacobsthal(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    if (count >= 1)
        seq.push_back(0);
    if (count >= 2)
        seq.push_back(1);
    for (int i = 2; i < count; ++i)
        seq.push_back(seq[i - 1] + 2 * seq[i - 2]);
    return seq;
}

static std::vector<cpp_int> genNarayanaCows(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    for (int i = 0; i < 3 && i < count; ++i)
        seq.push_back(1);
    for (int i = 3; i < count; ++i)
        seq.push_back(seq[i - 1] + seq[i - 3]);
    return seq;
}

static std::vector<cpp_int> genCatalan(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    if (count >= 1)
        seq.push_back(1);
    for (int n = 1; n < count; ++n)
    {
        cpp_int sum = 0;
        for (int i = 0; i < n; ++i)
            sum += seq[i] * seq[n - 1 - i];
        seq.push_back(sum);
    }
    return seq;
}

static std::vector<cpp_int> genHofstadterQ(int count)
{
    std::vector<cpp_int> seq(count + 1);
    if (count >= 1)
        seq[1] = 1;
    if (count >= 2)
        seq[2] = 1;
    for (int n = 3; n <= count; ++n)
    {
        cpp_int i1 = (cpp_int)n - seq[n - 1];
        cpp_int i2 = (cpp_int)n - seq[n - 2];
        seq[n] = seq[(size_t)i1.convert_to<size_t>()] + seq[(size_t)i2.convert_to<size_t>()];
    }
    std::vector<cpp_int> out;
    out.reserve(count);
    for (int i = 1; i <= count; ++i)
        out.push_back(seq[i]);
    return out;
}

enum SeqType
{
    Fibonacci = 0,
    Tribonacci,
    Knacci,
    Pell,
    Jacobsthal,
    NarayanaCows,
    Catalan,
    HofstadterQ,
    Collatz,
    Kaprekar,
    Recaman,
    Triangular,
    Lucas,
    Mersenne
};

static std::vector<cpp_int> genCollatz(int count, long long start)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    cpp_int n = start;
    for (int i = 0; i < count; ++i)
    {
        seq.push_back(n);
        if (n % 2 == 0)
            n /= 2;
        else
            n = 3 * n + 1;
    }
    return seq;
}

static int digitCount(long long v)
{
    int d = 1;
    while (v >= 10)
    {
        v /= 10;
        ++d;
    }
    return d;
}

static std::vector<cpp_int> genKaprekar(int count, long long start)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    const int digits = std::max(4, digitCount(start));

    long long n = start;
    for (int i = 0; i < count; ++i)
    {
        seq.push_back(cpp_int(n));

        std::string s = std::to_string(n);
        if ((int)s.size() < digits)
            s = std::string(digits - (int)s.size(), '0') + s;

        std::string desc = s, asc = s;
        std::sort(desc.begin(), desc.end(), std::greater<char>());
        std::sort(asc.begin(), asc.end());

        n = std::stoll(desc) - std::stoll(asc);
    }
    return seq;
}

static std::vector<cpp_int> genRecaman(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    std::unordered_set<long long> seen;
    long long a = 0;
    for (int i = 0; i < count; ++i)
    {
        seq.push_back(cpp_int(a));
        seen.insert(a);
        const long long step = i + 1;
        const long long back = a - step;
        a = (back > 0 && seen.find(back) == seen.end()) ? back : a + step;
    }
    return seq;
}

static std::vector<cpp_int> genTriangular(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    for (int n = 0; n < count; ++n)
        seq.push_back(cpp_int((long long)n * (n + 1) / 2));
    return seq;
}

static std::vector<cpp_int> genLucas(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    if (count >= 1)
        seq.push_back(2);
    if (count >= 2)
        seq.push_back(1);
    for (int i = 2; i < count; ++i)
        seq.push_back(seq[i - 1] + seq[i - 2]);
    return seq;
}

static std::vector<cpp_int> genMersenne(int count)
{
    std::vector<cpp_int> seq;
    seq.reserve(count);
    cpp_int p = 1;
    for (int i = 0; i < count; ++i)
    {
        p *= 2;
        seq.push_back(p - 1);
    }
    return seq;
}

static QString descriptionFor(int type)
{
    switch (type)
    {
    case Fibonacci:
        return QStringLiteral(
            "<b>Числа Фибоначчи</b> — самая известная рекуррентная последовательность.<br>"
            "<i>Fₙ = Fₙ₋₁ + Fₙ₋₂</i>, начало: 1, 1, 2, 3, 5, 8, 13, 21, 34…<br><br>"
            "Отношение соседних членов стремится к золотому сечению φ ≈ 1.618, поэтому эти числа "
            "встречаются в филлотаксисе (расположение листьев и семян), в форме раковин и спиралей. "
            "В информатике на них основаны «фибоначчиев поиск» и оценки роста некоторых алгоритмов.");
    case Tribonacci:
        return QStringLiteral(
            "<b>Числа Трибоначчи</b> — обобщение Фибоначчи на три слагаемых.<br>"
            "<i>Tₙ = Tₙ₋₁ + Tₙ₋₂ + Tₙ₋₃</i>, начало: 1, 1, 1, 3, 5, 9, 17, 31, 57…<br><br>"
            "Скорость роста определяется корнем уравнения x³ = x² + x + 1 (так называемая "
            "постоянная Трибоначчи ≈ 1.839). Встречаются в комбинаторике — например, при подсчёте "
            "способов разбиения и в задачах о композициях с ограничениями.");
    case Knacci:
        return QStringLiteral(
            "<b>k-наччи</b> — обобщение Фибоначчи на произвольное число слагаемых k.<br>"
            "Каждый член равен сумме k предыдущих, начало — k единиц.<br><br>"
            "При k = 2 получаются числа Фибоначчи, при k = 3 — Трибоначчи, при k = 4 — Тетраначчи "
            "и т.д. Чем больше k, тем ближе скорость роста к 2 (каждый член почти удваивается). "
            "Используются в теории кодирования и в задачах о подсчёте последовательностей с памятью.");
    case Pell:
        return QStringLiteral(
            "<b>Числа Пелля</b> — решения задачи о приближении √2 рациональными дробями.<br>"
            "<i>Pₙ = 2·Pₙ₋₁ + Pₙ₋₂</i>, начало: 0, 1, 2, 5, 12, 29, 70, 169…<br><br>"
            "Отношение соседних членов стремится к 1 + √2 ≈ 2.414. Числа Пелля дают минимальные "
            "решения уравнения x² − 2y² = ±1 — классического уравнения Пелля, которым занимались "
            "ещё древнеиндийские математики.");
    case Jacobsthal:
        return QStringLiteral(
            "<b>Числа Якобсталя</b> — ещё одна линейная рекуррентность второго порядка.<br>"
            "<i>Jₙ = Jₙ₋₁ + 2·Jₙ₋₂</i>, начало: 0, 1, 1, 3, 5, 11, 21, 43…<br><br>"
            "Явная формула: Jₙ = (2ⁿ − (−1)ⁿ) / 3. Появляются в комбинаторике: например, столько "
            "существует способов замостить полосу длины n домино и «тримино» определённого вида. "
            "Используются и в теории чисел — в задачах о простых числах Якобсталя.");
    case NarayanaCows:
        return QStringLiteral(
            "<b>Коровы Нараяны</b> — модель роста стада, придуманная индийским математиком "
            "Нараяной Пандитой (XIV век).<br>"
            "<i>Nₙ = Nₙ₋₁ + Nₙ₋₃</i>, начало: 1, 1, 1, 2, 3, 4, 6, 9, 13…<br><br>"
            "Каждая корова приносит одного телёнка на третий год жизни, поэтому прирост зависит "
            "от численности три года назад. Последовательность близка к Фибоначчи и описывает "
            "реалистичную динамику популяции с задержкой.");
    case Catalan:
        return QStringLiteral(
            "<b>Числа Каталана</b> — одна из главных комбинаторных последовательностей.<br>"
            "<i>Cₙ = Σ Cᵢ·Cₙ₋₁₋ᵢ</i>, начало: 1, 1, 2, 5, 14, 42, 132, 429…<br><br>"
            "Cₙ считает число правильных скобочных последовательностей из n пар скобок, число "
            "двоичных деревьев с n узлами, число триангуляций выпуклого (n+2)-угольника и многое "
            "другое. Явная формула: Cₙ = (2n)! / ((n+1)!·n!).");
    case HofstadterQ:
        return QStringLiteral(
            "<b>Последовательность Хофштадтера Q</b> — пример «самоописывающей» рекурсии.<br>"
            "<i>Q(n) = Q(n − Q(n−1)) + Q(n − Q(n−2))</i>, Q(1) = Q(2) = 1.<br>"
            "Начало: 1, 1, 2, 3, 3, 4, 5, 5, 6, 6, 6, 8…<br><br>"
            "Значения выглядят хаотично, хотя правило простое. Известно, что Q(n) растёт примерно "
            "как n/2, но открытые вопросы остаются: например, не доказано, что последовательность "
            "определена для всех n.");
    case Collatz:
        return QStringLiteral(
            "<b>Гипотеза Коллатца (проблема 3n + 1)</b> — одна из самых знаменитых нерешённых "
            "задач математики.<br>"
            "Правило: если n чётно — делим на 2; если нечётно — берём 3n + 1.<br><br>"
            "Гипотеза утверждает, что любая траектория рано или поздно приходит к 1. Например, "
            "для старта 27 до единицы требуется 111 шагов. Утверждение проверено для огромных "
            "чисел (до ~2⁶⁸), но доказательства нет до сих пор, и никто не знает, существуют ли "
            "другие циклы. Стартовое число задаётся полем «Старт».");
    case Kaprekar:
        return QStringLiteral(
            "<b>Постоянная Капрекара</b> — процедура, которая приводит почти любое число к "
            "фиксированной точке.<br>"
            "Берут цифры числа, составляют из них наибольшее и наименьшее числа и вычитают.<br><br>"
            "Для четырёх цифр процесс не более чем за 7 шагов сходится к 6174, для трёх — к 495. "
            "Например: 3524 → 5432 − 2345 = 3087 → 8730 − 0378 = 8352 → 8532 − 2358 = 6174. "
            "Исключение — числа из одинаковых цифр, они дают 0. Короткие числа дополняются "
            "ведущими нулями.");
    case Recaman:
        return QStringLiteral(
            "<b>Последовательность Рекамана</b> — «шаг назад, иначе шаг вперёд».<br>"
            "a(0) = 0; a(n) = a(n−1) − n, если результат положителен и ещё не встречался, "
            "иначе a(n) = a(n−1) + n.<br>"
            "Начало: 0, 1, 3, 6, 2, 7, 13, 20, 12, 21…<br><br>"
            "Если рисовать её дугами между точками на числовой прямой, получается красивый "
            "«ковёр» без пересечений. Открытый вопрос: встречается ли каждое натуральное число "
            "в этой последовательности хотя бы раз.");
    case Triangular:
        return QStringLiteral(
            "<b>Треугольные числа</b> — суммы первых n натуральных чисел.<br>"
            "<i>Tₙ = n(n + 1)/2</i>, начало: 0, 1, 3, 6, 10, 15, 21, 28…<br><br>"
            "Столько точек нужно, чтобы выложить равносторонний треугольник из n рядов. Именно "
            "треугольными числами пользовался юный Гаусс, складывая 1 + 2 + … + 100. Полезное "
            "свойство: Tₙ + Tₙ₋₁ = n², поэтому каждое нечётное число — разность двух соседних "
            "треугольных.");
    case Lucas:
        return QStringLiteral(
            "<b>Числа Люка</b> — «соседняя» последовательность к числам Фибоначчи.<br>"
            "<i>Lₙ = Lₙ₋₁ + Lₙ₋₂</i>, но начало другое: 2, 1, 3, 4, 7, 11, 18, 29…<br><br>"
            "Связаны с Фибоначчи соотношением Lₙ = Fₙ₋₁ + Fₙ₊₁, а также формулой Lₙ = φⁿ + ψⁿ, "
            "где φ — золотое сечение. Применяются в проверках простоты (тест Люка — Лемера) и в "
            "задачах о представлении чисел.");
    case Mersenne:
        return QStringLiteral(
            "<b>Числа Мерсенна</b> — числа вида 2ⁿ − 1.<br>"
            "Начало: 1, 3, 7, 15, 31, 63, 127…<br><br>"
            "Если такое число простое, его называют простым числом Мерсенна; тогда n обязано быть "
            "простым (но не наоборот). Каждому простому числу Мерсенна соответствует чётное "
            "совершенное число — это доказал ещё Евклид. Поиск таких чисел идёт в проекте GIMPS, "
            "и именно там находят самые большие известные простые числа.");
    default:
        return QString();
    }
}

// Небольшой график значений последовательности.
class SequencePlot : public QWidget
{
public:
    explicit SequencePlot(QWidget *parent = nullptr) : QWidget(parent)
    {
        setMinimumSize(240, 180);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }

    void setData(const std::vector<double> &values, bool logScale)
    {
        values_ = values;
        logScale_ = logScale;
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int W = width();
        const int H = height();
        const int left = 56, right = 14, top = 18, bottom = 34;
        const QRectF area(left, top, W - left - right, H - top - bottom);

        p.setPen(QPen(Theme::border(), 1));
        p.setBrush(Theme::surface());
        p.drawRoundedRect(QRectF(0.5, 0.5, W - 1.0, H - 1.0), 6, 6);

        double ymin = std::numeric_limits<double>::infinity();
        double ymax = -std::numeric_limits<double>::infinity();
        for (double v : values_)
        {
            if (!std::isfinite(v))
                continue;
            ymin = std::min(ymin, v);
            ymax = std::max(ymax, v);
        }

        if (values_.size() < 2 || !(ymin <= ymax))
        {
            p.setPen(QColor(0x8a, 0x83, 0x75));
            p.drawText(rect(), Qt::AlignCenter, QStringLiteral("Нет данных"));
            return;
        }
        if (ymax - ymin < 1e-12)
        {
            ymin -= 1.0;
            ymax += 1.0;
        }
        const double pad = (ymax - ymin) * 0.08;
        ymin -= pad;
        ymax += pad;

        auto toX = [&](int i)
        {
            return area.left() + area.width() * i / double(values_.size() - 1);
        };
        auto toY = [&](double v)
        {
            return area.bottom() - (v - ymin) / (ymax - ymin) * area.height();
        };

        QFont smallFont = p.font();
        smallFont.setPointSizeF(std::max(7.0, smallFont.pointSizeF() - 1.5));
        p.setFont(smallFont);
        const QFontMetrics fm(smallFont);

        const double yStep = niceStep(ymax - ymin, 5);
        for (double y = std::ceil(ymin / yStep) * yStep; y <= ymax + yStep * 1e-6; y += yStep)
        {
            p.setPen(QPen(Theme::grid(), 1, Qt::DashLine));
            const double py = toY(y);
            p.drawLine(QPointF(area.left(), py), QPointF(area.right(), py));

            const QString s = formatTick(y, yStep);
            p.setPen(Theme::ink());
            p.drawText(QPointF(area.left() - 6 - fm.horizontalAdvance(s), py + fm.ascent() / 3.0), s);
        }

        const int n = int(values_.size());
        const int indexStep = std::max(1, int(std::round(niceStep(std::max(1, n - 1), 6))));
        for (int i = 0; i < n; i += indexStep)
        {
            p.setPen(QPen(Theme::grid(), 1, Qt::DashLine));
            const double px = toX(i);
            p.drawLine(QPointF(px, area.top()), QPointF(px, area.bottom()));

            const QString s = QString::number(i);
            p.setPen(Theme::ink());
            p.drawText(QPointF(px - fm.horizontalAdvance(s) / 2.0, area.bottom() + fm.ascent() + 4), s);
        }

        if (ymin <= 0 && ymax >= 0)
        {
            p.setPen(QPen(Theme::ink(), 1));
            p.drawLine(QPointF(area.left(), toY(0)), QPointF(area.right(), toY(0)));
        }

        if (logScale_)
        {
            p.setPen(QColor(0x8a, 0x83, 0x75));
            p.drawText(QPointF(area.left(), area.top() - 4), QStringLiteral("log₁₀(1 + aₙ)"));
        }

        p.setPen(QPen(Theme::accent(), 2));
        QPainterPath path;
        bool started = false;
        for (int i = 0; i < (int)values_.size(); ++i)
        {
            if (!std::isfinite(values_[i]))
            {
                started = false;
                continue;
            }
            const QPointF pt(toX(i), toY(values_[i]));
            if (!started)
            {
                path.moveTo(pt);
                started = true;
            }
            else
            {
                path.lineTo(pt);
            }
        }
        p.drawPath(path);
    }

private:
    std::vector<double> values_;
    bool logScale_ = false;
};

SequencesTab::SequencesTab(QWidget *parent) : QWidget(parent)
{
    auto *layout = new QVBoxLayout(this);

    auto *topRow = new QHBoxLayout;
    topRow->addWidget(new QLabel("Последовательность:"));
    typeBox = new QComboBox;
    typeBox->addItem("Фибоначчи (k = 2)", int(Fibonacci));
    typeBox->addItem("Трибоначчи (k = 3)", int(Tribonacci));
    typeBox->addItem("k-наччи (произвольное k)", int(Knacci));
    typeBox->addItem("Числа Пелля", int(Pell));
    typeBox->addItem("Числа Якобсталя", int(Jacobsthal));
    typeBox->addItem("Коровы Нараяны", int(NarayanaCows));
    typeBox->addItem("Числа Каталана", int(Catalan));
    typeBox->addItem("Последовательность Хофштадтера Q", int(HofstadterQ));
    typeBox->addItem("Гипотеза Коллатца (3n + 1)", int(Collatz));
    typeBox->addItem("Постоянная Капрекара (6174)", int(Kaprekar));
    typeBox->addItem("Последовательность Рекамана", int(Recaman));
    typeBox->addItem("Треугольные числа", int(Triangular));
    typeBox->addItem("Числа Люка", int(Lucas));
    typeBox->addItem("Числа Мерсенна", int(Mersenne));
    topRow->addWidget(typeBox);

    kLabel = new QLabel("k:");
    kBox = new QSpinBox;
    kBox->setRange(2, 50);
    kBox->setValue(4);
    topRow->addWidget(kLabel);
    topRow->addWidget(kBox);

    startLabel = new QLabel("Старт:");
    startBox = new QSpinBox;
    startBox->setRange(1, 99999999);
    startBox->setValue(1234);
    startLabel->setToolTip("Для Коллатца — натуральное число, для Капрекары — исходное число");
    startBox->setToolTip(startLabel->toolTip());
    topRow->addWidget(startLabel);
    topRow->addWidget(startBox);

    topRow->addStretch();
    layout->addLayout(topRow);

    descLabel = new QLabel;
    descLabel->setWordWrap(true);
    descLabel->setTextFormat(Qt::RichText);
    descLabel->setStyleSheet("color: #4a505e; background-color: #fffdf7;"
                             "border: 1px solid #e6dfcd; border-radius: 6px; padding: 8px;");
    layout->addWidget(descLabel);

    auto *ctrlRow = new QHBoxLayout;
    ctrlRow->addWidget(new QLabel("Количество:"));
    countBox = new QSpinBox;
    countBox->setRange(1, 500);
    countBox->setValue(20);
    ctrlRow->addWidget(countBox);
    generateBtn = new QPushButton("Сгенерировать");
    ctrlRow->addWidget(generateBtn);
    ctrlRow->addStretch();
    layout->addLayout(ctrlRow);

    table = new QTableWidget;
    table->setColumnCount(2);
    table->setHorizontalHeaderLabels({"№", "Значение"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    plot = new SequencePlot;

    auto *contentRow = new QHBoxLayout;
    contentRow->addWidget(table, 3);
    contentRow->addWidget(plot, 2);
    layout->addLayout(contentRow, 1);

    connect(generateBtn, &QPushButton::clicked, this, &SequencesTab::onGenerate);
    connect(typeBox, &QComboBox::currentIndexChanged, this, &SequencesTab::onTypeChanged);
    connect(typeBox, &QComboBox::currentIndexChanged, this, &SequencesTab::onGenerate);

    onTypeChanged(typeBox->currentIndex());
    onGenerate();
}

void SequencesTab::onTypeChanged(int index)
{
    const int type = typeBox->itemData(index).toInt();
    descLabel->setText(descriptionFor(type));

    const bool showK = (type == Knacci);
    kBox->setVisible(showK);
    kLabel->setVisible(showK);

    const bool showStart = (type == Collatz || type == Kaprekar);
    startBox->setVisible(showStart);
    startLabel->setVisible(showStart);
}

void SequencesTab::onGenerate()
{
    const int count = countBox->value();
    const int type = typeBox->currentData().toInt();

    std::vector<cpp_int> seq;
    switch (type)
    {
    case Fibonacci:
        seq = genKbonacci(count, 2);
        break;
    case Tribonacci:
        seq = genKbonacci(count, 3);
        break;
    case Knacci:
        seq = genKbonacci(count, kBox->value());
        break;
    case Pell:
        seq = genPell(count);
        break;
    case Jacobsthal:
        seq = genJacobsthal(count);
        break;
    case NarayanaCows:
        seq = genNarayanaCows(count);
        break;
    case Catalan:
        seq = genCatalan(count);
        break;
    case HofstadterQ:
        seq = genHofstadterQ(count);
        break;
    case Collatz:
        seq = genCollatz(count, startBox->value());
        break;
    case Kaprekar:
        seq = genKaprekar(count, startBox->value());
        break;
    case Recaman:
        seq = genRecaman(count);
        break;
    case Triangular:
        seq = genTriangular(count);
        break;
    case Lucas:
        seq = genLucas(count);
        break;
    case Mersenne:
        seq = genMersenne(count);
        break;
    default:
        return;
    }

    table->setRowCount((int)seq.size());
    for (int i = 0; i < (int)seq.size(); ++i)
    {
        table->setItem(i, 0, new QTableWidgetItem(QString::number(i)));
        table->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(seq[i].convert_to<std::string>())));
    }

    std::vector<double> values(seq.size());
    bool needsLog = false;
    for (size_t i = 0; i < seq.size(); ++i)
    {
        values[i] = seq[i].convert_to<double>();
        if (!std::isfinite(values[i]))
        {
            needsLog = true;
            break;
        }
    }
    if (needsLog)
    {
        for (size_t i = 0; i < seq.size(); ++i)
        {
            if (seq[i] == 0)
                values[i] = 0.0;
            else
                values[i] = 0.3010299956639812 * double(boost::multiprecision::msb(seq[i]) + 1);
        }
    }
    plot->setData(values, needsLog);
}
