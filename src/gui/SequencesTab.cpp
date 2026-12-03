#include "SequencesTab.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QHeaderView>
#include <boost/multiprecision/cpp_int.hpp>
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

SequencesTab::SequencesTab(QWidget *parent) : QWidget(parent) {
    auto *layout = new QVBoxLayout(this);

    auto *topRow = new QHBoxLayout;
    topRow->addWidget(new QLabel("Последовательность:"));
    typeBox = new QComboBox;
    typeBox->addItem("Фибоначчи (k=2)");
    typeBox->addItem("Трибоначчи (k=3)");
    typeBox->addItem("k-наччи (произвольное k)");
    typeBox->addItem("Числа Пелля");
    typeBox->addItem("Числа Якобсталя");
    typeBox->addItem("Коровы Нараяны");
    typeBox->addItem("Числа Каталана");
    typeBox->addItem("Последовательность Хофштадтера Q");
    topRow->addWidget(typeBox);

    kLabel = new QLabel("k:");
    kBox = new QSpinBox;
    kBox->setRange(2, 50);
    kBox->setValue(4);
    topRow->addWidget(kLabel);
    topRow->addWidget(kBox);
    topRow->addStretch();
    layout->addLayout(topRow);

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
    table->setHorizontalHeaderLabels({"Индекс", "Значение"});
    table->horizontalHeader()->setStretchLastSection(true);
    table->verticalHeader()->setVisible(false);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    layout->addWidget(table);

    connect(generateBtn, &QPushButton::clicked, this, &SequencesTab::onGenerate);
    connect(typeBox, &QComboBox::currentIndexChanged, this, &SequencesTab::onTypeChanged);

    onTypeChanged(typeBox->currentIndex());
}

void SequencesTab::onTypeChanged(int index) {
    bool showK = (index == 2);
    kBox->setVisible(showK);
    kLabel->setVisible(showK);
}

void SequencesTab::onGenerate() {
    int count = countBox->value();
    int idx = typeBox->currentIndex();

    std::vector<cpp_int> seq;
    switch (idx) {
        case 0: seq = genKbonacci(count, 2); break;
        case 1: seq = genKbonacci(count, 3); break;
        case 2: seq = genKbonacci(count, kBox->value()); break;
        case 3: seq = genPell(count); break;
        case 4: seq = genJacobsthal(count); break;
        case 5: seq = genNarayanaCows(count); break;
        case 6: seq = genCatalan(count); break;
        case 7: seq = genHofstadterQ(count); break;
        default: return;
    }

    table->setRowCount((int)seq.size());
    for (int i = 0; i < (int)seq.size(); ++i) {
        table->setItem(i, 0, new QTableWidgetItem(QString::number(i)));
        table->setItem(i, 1, new QTableWidgetItem(
            QString::fromStdString(seq[i].convert_to<std::string>())));
    }
}