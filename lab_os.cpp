#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>
#include <mutex>

using namespace std;

mutex cout_mtx; // Для коректного виведення в консоль з різних потоків

// Функція для множення частини матриці
void multiplyWorker(const vector<vector<int>>& A, const vector<vector<int>>& B, vector<vector<int>>& C, 
                    int start_idx, int end_idx, int m, int k, bool print_progress) {
    for (int idx = start_idx; idx < end_idx; ++idx) {
        int row = idx / k;
        int col = idx % k;
        int sum = 0;
        for (int i = 0; i < m; ++i) {
            sum += A[row][i] * B[i][col];
        }
        C[row][col] = sum;
        
        if (print_progress) {
            lock_guard<mutex> lock(cout_mtx);
            cout << "[Потік " << this_thread::get_id() << "] [" << row << "," << col << "]=" << sum << "\n";
        }
    }
}

void runMatrixTask() {
    cout << "=== 1.1. Демонстрація паралелізму (Матриці 3x3) ===\n";
    int n = 3, m = 3, k = 3;
    vector<vector<int>> A(n, vector<int>(m, 2));
    vector<vector<int>> B(m, vector<int>(k, 3));
    vector<vector<int>> C(n, vector<int>(k, 0));

    int total_elements = n * k;
    int num_threads_demo = 3;
    vector<thread> threads;
    int chunk_size = total_elements / num_threads_demo;

    for (int i = 0; i < num_threads_demo; ++i) {
        int start = i * chunk_size;
        int end = (i == num_threads_demo - 1) ? total_elements : start + chunk_size;
        threads.emplace_back(multiplyWorker, cref(A), cref(B), ref(C), start, end, m, k, true);
    }
    for (auto& t : threads) t.join();

    cout << "\n=== 1.2. Дослідження швидкодії (Матриці 500x500) ===\n";
    n = 500; m = 500; k = 500;
    A.assign(n, vector<int>(m, 1));
    B.assign(m, vector<int>(k, 1));
    C.assign(n, vector<int>(k, 0));
    total_elements = n * k;

    int hardware_threads = thread::hardware_concurrency();
    cout << "Доступно апаратних потоків: " << hardware_threads << "\n\n";

    vector<int> thread_counts = {1, 2, 4, 8, hardware_threads, hardware_threads * 2};

    for (int t_count : thread_counts) {
        threads.clear();
        chunk_size = total_elements / t_count;
        
        auto start_time = chrono::high_resolution_clock::now();

        for (int i = 0; i < t_count; ++i) {
            int start = i * chunk_size;
            int end = (i == t_count - 1) ? total_elements : start + chunk_size;
            threads.emplace_back(multiplyWorker, cref(A), cref(B), ref(C), start, end, m, k, false);
        }
        for (auto& t : threads) t.join();

        auto end_time = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::milliseconds>(end_time - start_time);
        
        cout << "Кількість потоків: " << t_count << " \t| Час: " << duration.count() << " мс\n";
    }
}
int main() {
    runMatrixTask();
    return 0;
}
