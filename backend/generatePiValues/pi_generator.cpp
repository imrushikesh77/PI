/**
 * @file pi_generator.cpp
 * @brief Calculates a specified range of digits of Pi using multiple CPU cores.
 *
 * This program uses the Chudnovsky algorithm implemented with a binary splitting
 * method and parallelized using OpenMP to leverage all available CPU cores.
 * This significantly speeds up the calculation of a large number of digits.
 *
 * It uses a file-based lock (`flock`) to prevent race conditions. The output
 * file is formatted with 100 digits per line for readability.
 *
 * To compile, you need GMP and OpenMP support in your compiler (standard with modern g++).
 * Compilation command: g++ pi_generator.cpp -o pi_gen -fopenmp -lgmp -lgmpxx -std=c++11
 *
 * Usage:
 * ./pi_gen --start=<start_pos> --count=<num_digits> --output=<filepath>
 */

#include <iostream>
#include <fstream>
#include <string>
#include <cmath>
#include <stdexcept>
#include <vector>

// POSIX headers for file locking
#include <sys/file.h>
#include <unistd.h>
#include <fcntl.h>

// GMP header for high-precision arithmetic
#include <gmp.h>

// OpenMP header for parallelization
#include <omp.h>

// Constants for the Chudnovsky algorithm
#define A 13591409
#define B 545140134
#define C 640320
#define D 12
const unsigned long long C3_OVER_24 = 10939058860032000ULL; // C^3/24

// For binary splitting, we calculate P, Q, T.
void chudnovsky_bs(long a, long b, mpz_t p, mpz_t q, mpz_t t)
{
    if (b - a == 1)
    {
        // Base case of the recursion
        // p_b = (6b-5)(2b-1)(6b-1)
        mpz_set_ui(p, (6 * b - 5));
        mpz_mul_ui(p, p, (2 * b - 1));
        mpz_mul_ui(p, p, (6 * b - 1));
        if ((b & 1) == 1)
        { // if b is odd
            mpz_neg(p, p);
        }

        // q_b = C^3/24 * b^3
        mpz_set_ui(q, b);
        mpz_pow_ui(q, q, 3);
        mpz_mul_ui(q, q, C3_OVER_24);

        // t_b = (A + B*b) * p_b
        mpz_set_ui(t, b);
        mpz_mul_ui(t, t, B);
        mpz_add_ui(t, t, A);
        mpz_mul(t, t, p);
    }
    else
    {
        // Recursive step
        long mid = a + (b - a) / 2;
        mpz_t p1, q1, t1, p2, q2, t2;
        mpz_init(p1);
        mpz_init(q1);
        mpz_init(t1);
        mpz_init(p2);
        mpz_init(q2);
        mpz_init(t2);

// Create parallel tasks for the two halves of the range
#pragma omp task shared(p1, q1, t1)
        chudnovsky_bs(a, mid, p1, q1, t1);

#pragma omp task shared(p2, q2, t2)
        chudnovsky_bs(mid, b, p2, q2, t2);

// Wait for both tasks to complete
#pragma omp taskwait

        // Combine results: p = p1*p2, q = q1*q2, t = q2*t1 + p1*t2
        mpz_mul(p, p1, p2);
        mpz_mul(q, q1, q2);
        mpz_mul(t1, t1, q2);
        mpz_mul(t2, t2, p1);
        mpz_add(t, t1, t2);

        mpz_clear(p1);
        mpz_clear(q1);
        mpz_clear(t1);
        mpz_clear(p2);
        mpz_clear(q2);
        mpz_clear(t2);
    }
}

/**
 * @brief Calculates Pi using a parallelized binary splitting method.
 * @param num_digits The total number of decimal digits to calculate.
 * @return A dynamically allocated C-style string containing Pi. The caller must free this string.
 */
char *calculate_pi_parallel(long num_digits)
{
    long precision_bits = num_digits * std::log2(10) + 16;
    long num_iterations = (num_digits / 14) + 2;

    mpz_t p, q, t;
    mpz_init(p);
    mpz_init(q);
    mpz_init(t);

// Use OpenMP to parallelize the binary splitting recursion
#pragma omp parallel
    {
#pragma omp single
        chudnovsky_bs(0, num_iterations, p, q, t);
    }

    // Final calculation of Pi from P, Q, T
    // Pi = (C * sqrt(C) * Q) / (D * (A*Q + T))
    mpf_t pi, temp, C_sqrt_C;
    mpf_set_default_prec(precision_bits);
    mpf_init(pi);
    mpf_init(temp);
    mpf_init(C_sqrt_C);

    mpz_t temp_z;
    mpz_init(temp_z);

    // Denominator part: D * (A*Q + T)
    mpz_mul_ui(temp_z, q, A);   // temp_z = A*Q
    mpz_add(temp_z, temp_z, t); // temp_z = A*Q + T
    mpf_set_z(pi, temp_z);      // pi = A*Q + T (as float)
    mpf_mul_ui(pi, pi, D);      // pi = D*(A*Q + T) (as float)

    // Numerator part: C * sqrt(C) * Q
    mpf_set_ui(C_sqrt_C, C);
    mpf_sqrt(C_sqrt_C, C_sqrt_C);
    mpf_mul_ui(C_sqrt_C, C_sqrt_C, C); // C_sqrt_C = C*sqrt(C)

    mpf_set_z(temp, q);            // temp = Q (as float)
    mpf_mul(temp, temp, C_sqrt_C); // temp = Q * C*sqrt(C)

    // Final division
    mpf_div(pi, temp, pi);

    // +4 for "3.", null terminator, and potential rounding/extra space
    char *buffer = new char[num_digits + 4];
    gmp_snprintf(buffer, num_digits + 4, "%.*Ff", num_digits, pi);

    mpz_clear(p);
    mpz_clear(q);
    mpz_clear(t);
    mpz_clear(temp_z);
    mpf_clear(pi);
    mpf_clear(temp);
    mpf_clear(C_sqrt_C);

    return buffer;
}

int main(int argc, char *argv[])
{
    long start_pos = 0;
    long count = 0;
    std::string output_file;
    std::string meta_file = "meta.json";
    const char *lock_file = "pi_gen.lock";

    // --- Argument Parsing ---
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg.rfind("--start=", 0) == 0)
        {
            start_pos = std::stol(arg.substr(8));
        }
        else if (arg.rfind("--count=", 0) == 0)
        {
            count = std::stol(arg.substr(8));
        }
        else if (arg.rfind("--output=", 0) == 0)
        {
            output_file = arg.substr(9);
        }
    }

    // --- Input Validation ---
    if (start_pos <= 0 || count <= 0 || output_file.empty())
    {
        std::cerr << "Usage: " << argv[0] << " --start=<start_pos> --count=<num_digits> --output=<filepath>" << std::endl;
        return 1;
    }

    // --- File Locking ---
    int lock_fd = open(lock_file, O_RDWR | O_CREAT, 0666);
    if (lock_fd == -1)
    {
        perror("Error opening lock file");
        return 1;
    }

    std::cout << "Attempting to acquire lock..." << std::endl;
    if (flock(lock_fd, LOCK_EX) == -1)
    {
        perror("Error acquiring lock");
        close(lock_fd);
        return 1;
    }
    std::cout << "Lock acquired. Proceeding with safe file operations." << std::endl;

    // --- Check Metadata (inside the lock) ---
    long current_total_digits = 0;
    std::ifstream meta_in(meta_file);
    if (meta_in.is_open())
    {
        std::string line;
        if (std::getline(meta_in, line))
        {
            size_t pos = line.find(":");
            size_t end_pos = line.find("}");
            if (pos != std::string::npos && end_pos != std::string::npos)
            {
                try
                {
                    std::string num_str = line.substr(pos + 1, end_pos - pos - 1);
                    num_str.erase(0, num_str.find_first_not_of(" \t\n\r"));
                    num_str.erase(num_str.find_last_not_of(" \t\n\r") + 1);
                    current_total_digits = std::stol(num_str);
                }
                catch (const std::exception &)
                { /* Ignore parse error */
                }
            }
        }
        meta_in.close();
    }

    long required_digits = start_pos + count - 1;

    // --- Main Logic (inside the lock) ---
    if (required_digits > current_total_digits)
    {
        std::cout << "Required digits (" << required_digits << ") exceed current total (" << current_total_digits << ")." << std::endl;
        std::cout << "Starting parallel Pi calculation on " << omp_get_max_threads() << " threads..." << std::endl;

        char *pi_string = calculate_pi_parallel(required_digits);

        std::cout << "Calculation complete. Appending to file..." << std::endl;
        std::ofstream out_stream(output_file, std::ios::app); // Open in append mode
        if (!out_stream.is_open())
        {
            std::cerr << "Error: Could not open output file " << output_file << std::endl;
        }
        else
        {
            long new_digits_to_write = required_digits - current_total_digits;
            long write_start_pos = current_total_digits;

            // --- FORMATTED WRITING LOGIC ---
            // Write digits one by one, adding a newline every 100 digits.
            for (long i = 0; i < new_digits_to_write; ++i)
            {
                // The Nth decimal digit is at index N+1 in the "3.14..." string.
                // The digit at position `write_start_pos + i + 1` is at index `write_start_pos + i + 2`.
                out_stream.put(pi_string[write_start_pos + i + 2]);

                // Check if a newline should be added.
                // The position of the digit we just wrote is (write_start_pos + i + 1).
                if ((write_start_pos + i + 1) % 100 == 0)
                {
                    out_stream.put('\n');
                }
            }
            out_stream.close();
            std::cout << "Successfully appended " << new_digits_to_write << " digits." << std::endl;
        }
        delete[] pi_string;

        // Update metadata file
        std::ofstream meta_out(meta_file, std::ios::trunc);
        if (meta_out.is_open())
        {
            meta_out << "{\"total_digits\": " << required_digits << "}\n";
            meta_out.close();
            std::cout << "Metadata file '" << meta_file << "' has been updated." << std::endl;
        }
        else
        {
            std::cerr << "Error: Could not open " << meta_file << " for writing." << std::endl;
        }
    }
    else
    {
        std::cout << "No new digits needed. Current total (" << current_total_digits << ") is sufficient." << std::endl;
    }

    // --- Release Lock ---
    std::cout << "Releasing lock." << std::endl;
    flock(lock_fd, LOCK_UN);
    close(lock_fd);

    return 0;
}
