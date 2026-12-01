#include "sequences.hpp"
#include "../utils/term.hpp"
#include <boost/multiprecision/cpp_int.hpp>
#include <iostream>
#include <string>
#include <vector>

using boost::multiprecision::cpp_int;

//  Общий помощник: спросить count и вывести последовательность
static int askCount()
{
    int count = 10;
    std::cout << "Сколько чисел вывести? ";
    std::cin >> count;
    std::cin.ignore();
    if (count < 1)
        count = 1;
    return count;
}

static void printSeq(const std::vector<cpp_int> &seq, const std::string &label)
{
    std::cout << "\n";
    for (size_t i = 0; i < seq.size(); ++i)
    {
        std::cout << term::color("  " + label + "[" + std::to_string(i) + "]", term::DIM)
                  << " = " << seq[i] << "\n";
    }
}

//  k-наччи
static void runKbonacci()
{
    term::clearScreen();
    term::title("k-наччи", term::MAGENTA);
    std::cout << term::color("Каждое число = сумма k предыдущих. Начало: k единиц.\n", term::DIM);
    std::cout << term::color("k=2 — Фибоначчи, k=3 — трибоначчи, и т.д.\n\n", term::DIM);

    int k = 2;
    std::cout << "Введите k (2..50): ";
    std::cin >> k;
    std::cin.ignore();

    int count = askCount();

    if (k < 2 || k > 50)
    {
        std::cout << term::color("Некорректные параметры.\n", term::RED);
        return;
    }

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
    printSeq(seq, "a");
}

//  Своя линейная рекуррентность
static void runCustomRecurrence()
{
    term::clearScreen();
    term::title("Своя рекуррентность", term::MAGENTA);
    std::cout << term::color("a[n] = c1*a[n-1] + c2*a[n-2] + ... + ck*a[n-k]\n\n", term::DIM);

    int k;
    std::cout << "Порядок k: ";
    std::cin >> k;
    if (k < 1 || k > 20)
    {
        std::cout << term::color("k вне диапазона 1..20.\n", term::RED);
        std::cin.ignore();
        return;
    }

    std::vector<cpp_int> coeffs(k), init(k);
    std::cout << "Коэффициенты c1..ck: ";
    for (int i = 0; i < k; ++i)
        std::cin >> coeffs[i];

    std::cout << "Начальные a[0]..a[" << k - 1 << "]: ";
    for (int i = 0; i < k; ++i)
        std::cin >> init[i];

    int count = askCount();
    if (count < k)
        count = k;

    std::vector<cpp_int> seq = init;
    for (int i = k; i < count; ++i)
    {
        cpp_int sum = 0;
        for (int j = 1; j <= k; ++j)
            sum += coeffs[j - 1] * seq[i - j];
        seq.push_back(sum);
    }
    printSeq(seq, "a");
}

//  Пелль: P(n) = 2*P(n-1) + P(n-2), P(0)=0, P(1)=1
static void runPell()
{
    term::clearScreen();
    term::title("Числа Пелля", term::MAGENTA);
    std::cout << term::color("P(0)=0, P(1)=1,  P(n) = 2*P(n-1) + P(n-2)\n\n", term::DIM);

    int count = askCount();
    if (count < 1)
        count = 1;

    std::vector<cpp_int> seq;
    seq.reserve(count);
    if (count >= 1)
        seq.push_back(0);
    if (count >= 2)
        seq.push_back(1);
    for (int i = 2; i < count; ++i)
    {
        seq.push_back(2 * seq[i - 1] + seq[i - 2]);
    }
    printSeq(seq, "P");
}

//  Якобсталь: J(n) = J(n-1) + 2*J(n-2), J(0)=0, J(1)=1
static void runJacobsthal()
{
    term::clearScreen();
    term::title("Числа Якобсталя", term::MAGENTA);
    std::cout << term::color("J(0)=0, J(1)=1,  J(n) = J(n-1) + 2*J(n-2)\n\n", term::DIM);

    int count = askCount();
    if (count < 1)
        count = 1;

    std::vector<cpp_int> seq;
    seq.reserve(count);
    if (count >= 1)
        seq.push_back(0);
    if (count >= 2)
        seq.push_back(1);
    for (int i = 2; i < count; ++i)
    {
        seq.push_back(seq[i - 1] + 2 * seq[i - 2]);
    }
    printSeq(seq, "J");
}

//  Коровы Нараяны: N(n) = N(n-1) + N(n-3), N(0)=N(1)=N(2)=1
static void runNarayanaCows()
{
    term::clearScreen();
    term::title("Коровы Нараяны", term::MAGENTA);
    std::cout << term::color("N(0)=N(1)=N(2)=1,  N(n) = N(n-1) + N(n-3)\n\n", term::DIM);

    int count = askCount();
    if (count < 1)
        count = 1;

    std::vector<cpp_int> seq;
    seq.reserve(count);
    for (int i = 0; i < 3 && i < count; ++i)
        seq.push_back(1);
    for (int i = 3; i < count; ++i)
    {
        seq.push_back(seq[i - 1] + seq[i - 3]);
    }
    printSeq(seq, "N");
}

//  Каталан: C(0)=1, C(n) = sum_{i=0}^{n-1} C(i)*C(n-1-i)
static void runCatalan()
{
    term::clearScreen();
    term::title("Числа Каталана", term::MAGENTA);
    std::cout << term::color("C(0)=1,  C(n) = sum C(i)*C(n-1-i)\n\n", term::DIM);

    int count = askCount();
    if (count < 1)
        count = 1;

    std::vector<cpp_int> seq;
    seq.reserve(count);
    seq.push_back(1);
    for (int n = 1; n < count; ++n)
    {
        cpp_int sum = 0;
        for (int i = 0; i < n; ++i)
        {
            sum += seq[i] * seq[n - 1 - i];
        }
        seq.push_back(sum);
    }
    printSeq(seq, "C");
}


//  Хофштадтер Q
static void runHofstadterQ()
{
    term::clearScreen();
    term::title("Последовательность Хофштадтера Q", term::MAGENTA);
    std::cout << term::color("Q(1)=Q(2)=1,  Q(n) = Q(n-Q(n-1)) + Q(n-Q(n-2))\n\n", term::DIM);
    std::cout << term::color("Индексы — 1-based (Q(1) — первое число).\n\n", term::DIM);

    int count = askCount();
    if (count < 1)
        count = 1;

    // Индексация с 1: seq[1] = Q(1). seq[0] не используется.
    std::vector<cpp_int> seq(count + 1);
    if (count >= 1)
        seq[1] = 1;
    if (count >= 2)
        seq[2] = 1;

    for (int n = 3; n <= count; ++n)
    {
        // Индексы внутри должны попасть в [1, n-1], иначе это баг
        cpp_int i1 = (cpp_int)n - seq[n - 1];
        cpp_int i2 = (cpp_int)n - seq[n - 2];
        if (i1 < 1 || i1 > n - 1 || i2 < 1 || i2 > n - 1)
        {
            std::cout << term::color("Внутренний сбой индексов на n=" + std::to_string(n) + "\n", term::RED);
            return;
        }
        seq[n] = seq[(size_t)i1.convert_to<size_t>()] + seq[(size_t)i2.convert_to<size_t>()];
    }

    std::cout << "\n";
    for (int i = 1; i <= count; ++i)
    {
        std::cout << term::color("  Q[" + std::to_string(i) + "]", term::DIM)
                  << " = " << seq[i] << "\n";
    }
}

//  Меню последовательностей
void runSequences()
{
    while (true)
    {
        term::clearScreen();
        term::title("Последовательности", term::GREEN);
        std::cout << "\n";
        std::cout << "  " << term::color("1", term::YELLOW) << ") k-наччи (Фибоначчи, трибоначчи, ...)\n";
        std::cout << "  " << term::color("2", term::YELLOW) << ") Своя линейная рекуррентность\n";
        std::cout << "  " << term::color("3", term::YELLOW) << ") Числа Пелля\n";
        std::cout << "  " << term::color("4", term::YELLOW) << ") Числа Якобсталя\n";
        std::cout << "  " << term::color("5", term::YELLOW) << ") Коровы Нараяны\n";
        std::cout << "  " << term::color("6", term::YELLOW) << ") Числа Каталана\n";
        std::cout << "  " << term::color("7", term::YELLOW) << ") Последовательность Хофштадтера Q\n";
        std::cout << "  " << term::color("0", term::YELLOW) << ") Назад\n\n";
        std::cout << term::color("Выбор: ", term::CYAN);

        std::string ch;
        if (!std::getline(std::cin, ch))
            return;
        if (ch == "0" || ch == "back")
            return;

        if (ch == "1")
            runKbonacci();
        else if (ch == "2")
            runCustomRecurrence();
        else if (ch == "3")
            runPell();
        else if (ch == "4")
            runJacobsthal();
        else if (ch == "5")
            runNarayanaCows();
        else if (ch == "6")
            runCatalan();
        else if (ch == "7")
            runHofstadterQ();
        else
        {
            std::cout << term::color("Нет такого пункта.\n", term::RED);
        }

        std::cout << "\n"
                  << term::color("Нажмите Enter...", term::DIM);
        std::getline(std::cin, ch);
    }
}