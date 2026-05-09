#include "LinearAlgebra.h"
#include <cmath>

namespace fre
{
    Vector operator+(const Vector& a, const Vector& b)
    {
        Vector result = a;
        result += b;
        return result;
    }

    Vector& operator+=(Vector& a, const Vector& b)
    {
        if (a.size() != b.size())
            throw std::runtime_error("Vector size mismatch in operator +=");

        for (size_t i = 0; i < a.size(); ++i)
            a[i] += b[i];

        return a;
    }

    Vector operator-(const Vector& a, const Vector& b)
    {
        if (a.size() != b.size())
            throw std::runtime_error("Vector size mismatch in operator -");

        Vector result(a.size(), 0.0);
        for (size_t i = 0; i < a.size(); ++i)
            result[i] = a[i] - b[i];

        return result;
    }

    Vector& operator-=(Vector& a, const Vector& b)
    {
        if (a.size() != b.size())
            throw std::runtime_error("Vector size mismatch in operator -=");

        for (size_t i = 0; i < a.size(); ++i)
            a[i] -= b[i];

        return a;
    }

    Vector operator*(const Vector& v, const double& scalar)
    {
        Vector result(v.size(), 0.0);
        for (size_t i = 0; i < v.size(); ++i)
            result[i] = v[i] * scalar;

        return result;
    }

    Vector operator*(const double& scalar, const Vector& v)
    {
        return v * scalar;
    }

    Vector operator/(const Vector& v, const double& scalar)
    {
        if (std::abs(scalar) < 1e-12)
            throw std::runtime_error("Division by zero in operator /");

        Vector result(v.size(), 0.0);
        for (size_t i = 0; i < v.size(); ++i)
            result[i] = v[i] / scalar;

        return result;
    }

    Matrix operator+(const Matrix& A, const Matrix& B)
    {
        if (A.size() != B.size())
            throw std::runtime_error("Matrix row mismatch in operator +");

        if (A.empty())
            return {};

        for (size_t i = 0; i < A.size(); ++i)
        {
            if (A[i].size() != B[i].size())
                throw std::runtime_error("Matrix column mismatch in operator +");
        }

        Matrix result(A.size());
        for (size_t i = 0; i < A.size(); ++i)
            result[i] = A[i] + B[i];

        return result;
    }

    Matrix operator-(const Matrix& A, const Vector& v)
    {
        Matrix res = A;
        for (size_t i = 0; i < A.size(); ++i)
        {
            if (A[i].size() != v.size())
                throw std::runtime_error("Matrix column and vector size mismatch in operator -");
            res[i] -= v;
        }
        return res;
    }

    double mean(const Vector& v)
    {
        if (v.empty()) return 0.0;

        double sum = 0.0;
        for (size_t i = 0; i < v.size(); ++i)
            sum += v[i];

        return sum / static_cast<double>(v.size());
    }

    Vector cumsum(const Vector& v)
    {
        Vector result(v.size(), 0.0);
        double running_sum = 0.0;

        for (size_t i = 0; i < v.size(); ++i)
        {
            running_sum += v[i];
            result[i] = running_sum;
        }

        return result;
    }

    Vector square(const Vector& v)
    {
        Vector res(v.size(), 0.0);
        for (size_t i = 0; i < v.size(); ++i)
            res[i] = v[i] * v[i];

        return res;
    }

    Matrix square(const Matrix& A)
    {
        Matrix res = A;
        for (size_t i = 0; i < A.size(); ++i)
            res[i] = square(A[i]);

        return res;
    }

    Vector sqrt_vec(const Vector& v)
    {
        Vector res(v.size(), 0.0);
        for (size_t i = 0; i < v.size(); ++i)
        {
            if (v[i] < -1e-12)
                throw std::runtime_error("Square root of negative number");

            res[i] = std::sqrt(v[i] < 0.0 ? 0.0 : v[i]);
        }
        return res;
    }

    Vector colwise_mean(const Matrix& A)
    {
        if (A.empty()) return {};

        size_t cols = A[0].size();
        Vector sum(cols, 0.0);

        for (size_t i = 0; i < A.size(); ++i)
        {
            if (A[i].size() != cols)
                throw std::runtime_error("Inconsistent row sizes in matrix");
            sum += A[i];
        }

        return sum / static_cast<double>(A.size());
    }

    Vector colwise_std(const Matrix& A)
    {
        if (A.empty()) return {};

        Vector mean_vec = colwise_mean(A);
        return colwise_std(A, mean_vec);
    }

    Vector colwise_std(const Matrix& A, const Vector& mean_vec)
    {
        if (A.empty()) return {};

        size_t cols = mean_vec.size();
        Vector var(cols, 0.0);

        for (size_t i = 0; i < A.size(); ++i)
        {
            if (A[i].size() != cols)
                throw std::runtime_error("Inconsistent row sizes in matrix");

            for (size_t j = 0; j < cols; ++j)
            {
                double diff = A[i][j] - mean_vec[j];
                var[j] += diff * diff;
            }
        }

        return sqrt_vec(var / static_cast<double>(A.size()));
    }
}