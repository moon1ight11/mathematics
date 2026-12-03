#include "numerics.hpp"
#include "parser.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace num
{

    std::string toFunction(const std::string &equation)
    {
        const size_t pos = equation.find('=');
        if (pos == std::string::npos)
            return equation;
        return "(" + equation.substr(0, pos) + ") - (" + equation.substr(pos + 1) + ")";
    }

    double evalAt(const std::string &expr, double x)
    {
        Parser p;
        p.variables["x"] = x;
        return p.evaluate(expr);
    }

    double derivative(const std::string &expr, double x)
    {
        const double h = 1e-5 * std::max(1.0, std::fabs(x));
        Parser p;
        auto f = [&](double t)
        {
            p.variables["x"] = t;
            return p.evaluate(expr);
        };
        const double fp1 = f(x + h);
        const double fm1 = f(x - h);
        const double fp2 = f(x + 2.0 * h);
        const double fm2 = f(x - 2.0 * h);
        return (-fp2 + 8.0 * fp1 - 8.0 * fm1 + fm2) / (12.0 * h);
    }

    double integral(const std::string &expr, double a, double b)
    {
        if (!(a < b) && !(b < a))
            return 0.0;
        if (a > b)
            std::swap(a, b);

        const int n = 2000;
        const double h = (b - a) / n;

        Parser p;
        auto f = [&](double t)
        {
            p.variables["x"] = t;
            return p.evaluate(expr);
        };

        const double fa = f(a);
        const double fb = f(b);
        if (!std::isfinite(fa) || !std::isfinite(fb))
            throw std::runtime_error("Функция не определена на границе отрезка");

        double sum = 0.0;
        for (int i = 1; i < n; ++i)
        {
            const double v = f(a + i * h);
            if (!std::isfinite(v))
                throw std::runtime_error("Функция не определена внутри отрезка");
            sum += (i % 2 == 0) ? 2.0 * v : 4.0 * v;
        }
        return (h / 3.0) * (fa + fb + sum);
    }

    std::vector<double> solve(const std::string &equation, double a, double b)
    {
        const std::string expr = toFunction(equation);
        if (a > b)
            std::swap(a, b);

        Parser p;
        auto evalSafe = [&](double x, double &out)
        {
            try
            {
                p.variables["x"] = x;
                out = p.evaluate(expr);
                return std::isfinite(out);
            }
            catch (...)
            {
                return false;
            }
        };

        const int n = 2000;
        std::vector<double> roots;
        bool anyValid = false;

        auto addRoot = [&](double root)
        {
            const double tol = 1e-7 * std::max(1.0, std::fabs(root));
            for (double r : roots)
                if (std::fabs(r - root) <= tol)
                    return;
            roots.push_back(root);
        };

        double xPrev = a, fPrev = 0.0;
        bool prevValid = evalSafe(a, fPrev);
        anyValid = anyValid || prevValid;
        if (prevValid && fPrev == 0.0)
            addRoot(xPrev);

        for (int i = 1; i <= n; ++i)
        {
            const double x = a + (b - a) * i / n;
            double fx = 0.0;
            const bool curValid = evalSafe(x, fx);
            anyValid = anyValid || curValid;

            if (prevValid && curValid && ((fPrev < 0.0 && fx > 0.0) || (fPrev > 0.0 && fx < 0.0)))
            {
                double lo = xPrev, hi = x, flo = fPrev;
                for (int it = 0; it < 100 && (hi - lo) > 1e-13 * std::max(1.0, std::fabs(lo)); ++it)
                {
                    const double mid = 0.5 * (lo + hi);
                    double fm = 0.0;
                    if (!evalSafe(mid, fm))
                        break;
                    if (fm == 0.0)
                    {
                        lo = hi = mid;
                        break;
                    }
                    if ((flo < 0.0) != (fm < 0.0))
                        hi = mid;
                    else
                    {
                        lo = mid;
                        flo = fm;
                    }
                }
                addRoot(0.5 * (lo + hi));
            }
            else if (curValid && fx == 0.0)
            {
                addRoot(x);
            }

            xPrev = x;
            fPrev = fx;
            prevValid = curValid;
        }

        if (!anyValid)
            throw std::runtime_error("Не удалось вычислить уравнение на заданном отрезке");

        std::sort(roots.begin(), roots.end());
        return roots;
    }

    double volume(const std::vector<double> &z, int nx, int ny, double dx, double dy)
    {
        if (nx < 2 || ny < 2 || int(z.size()) != nx * ny)
            return std::numeric_limits<double>::quiet_NaN();

        double sum = 0.0;
        for (int j = 0; j < ny; ++j)
        {
            for (int i = 0; i < nx; ++i)
            {
                const double v = z[size_t(j) * nx + i];
                if (!std::isfinite(v))
                    return std::numeric_limits<double>::quiet_NaN();
                const double wx = (i == 0 || i == nx - 1) ? 0.5 : 1.0;
                const double wy = (j == 0 || j == ny - 1) ? 0.5 : 1.0;
                sum += v * wx * wy;
            }
        }
        return sum * dx * dy;
    }

} // namespace num
