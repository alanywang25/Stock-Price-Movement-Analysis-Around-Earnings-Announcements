#pragma once
#include <vector>
#include <stdexcept>

namespace fre {
    typedef std::vector<double> Vector;
    typedef std::vector<Vector> Matrix;

    // Basic Vector ops
    Vector operator+(const Vector& a, const Vector& b);
    Vector& operator+=(Vector& a, const Vector& b);
    
    Vector operator-(const Vector& a, const Vector& b);
    Vector& operator-=(Vector& a, const Vector& b);
    
    Vector operator*(const Vector& v, const double& scalar);
    Vector operator*(const double& scalar, const Vector& v);
    Vector operator/(const Vector& v, const double& scalar);

    // Basic Matrix ops
    Matrix operator+(const Matrix& A, const Matrix& B);
    // Subtract a vector from every row of a matrix
    Matrix operator-(const Matrix& A, const Vector& v);

    // Helpers
    double mean(const Vector& v);
    Vector cumsum(const Vector& v);

    Vector square(const Vector& v);
    Matrix square(const Matrix& A);
    Vector sqrt_vec(const Vector& v);

    Vector colwise_mean(const Matrix& A);
    Vector colwise_std(const Matrix& A);
    Vector colwise_std(const Matrix& A, const Vector& mean_vec);


}