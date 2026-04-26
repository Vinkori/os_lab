#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <mutex>
#include <atomic>
#include <barrier>

using namespace std;

// ==========================================
// ГЛОБАЛЬНІ ЗМІННІ ДЛЯ ЗАВДАННЯ 1
// ==========================================
mutex cout_mtx;

// ==========================================
// ГЛОБАЛЬНІ ЗМІННІ ДЛЯ ЗАВДАННЯ 2
// ==========================================
volatile int shared_v = 0; 
mutex mtx;
atomic<int> atomic_v{0};
const int ITERATIONS = 10'000'000;

// ==========================================
// БЛОК ЗАВДАННЯ 1: МНОЖЕННЯ МАТРИЦЬ
// ==========================================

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
    cout << "\n==========================================\n";
    cout << " ЗАВДАННЯ 1: Розпаралелення обчислень\n";
    cout << "==========================================\n\n";
    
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
    cout << "\n";
}

// ==========================================
// БЛОК ЗАВДАННЯ 2: СПІЛЬНА ПАМ'ЯТЬ
// ==========================================

void task21_RaceCondition() {
    for (int i = 0; i < ITERATIONS; ++i) shared_v++;
}

void task21_Mutex() {
    for (int i = 0; i < ITERATIONS; ++i) {
        lock_guard<mutex> lock(mtx);
        shared_v++;
    }
}

void task23_FastestCorrect() {
    int local_sum = 0;
    for (int i = 0; i < ITERATIONS; ++i) local_sum++;
    atomic_v.fetch_add(local_sum, memory_order_relaxed);
}

void runSharedMemoryTask() {
    cout << "\n==========================================\n";
    cout << " ЗАВДАННЯ 2: Робота зі спільною пам'яттю\n";
    cout << "==========================================\n\n";

    shared_v = 0;
    auto start = chrono::high_resolution_clock::now();
    thread t1(task21_RaceCondition); thread t2(task21_RaceCondition);
    t1.join(); t2.join();
    auto duration = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - start);
    cout << "2.1 Без блокування (Race Condition): v = " << shared_v << " (Очікувалося " << ITERATIONS * 2 << "). Час: " << duration.count() << " мс\n";

    shared_v = 0;
    start = chrono::high_resolution_clock::now();
    thread t3(task21_Mutex); thread t4(task21_Mutex);
    t3.join(); t4.join();
    duration = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - start);
    cout << "2.1 З критичною секцією (std::mutex): v = " << shared_v << ". Час: " << duration.count() << " мс\n";

    atomic_v = 0;
    start = chrono::high_resolution_clock::now();
    thread t5(task23_FastestCorrect); thread t6(task23_FastestCorrect);
    t5.join(); t6.join();
    duration = chrono::duration_cast<chrono::milliseconds>(chrono::high_resolution_clock::now() - start);
    cout << "2.3 Найшвидше (Локальні суми + atomic): v = " << atomic_v << ". Час: " << duration.count() << " мс\n";

    int sync_var = 0;
    barrier sync_point(2);

    auto step_by_step = [&]() {
        for (int i = 0; i < 1000; ++i) {
            int local_copy = sync_var;
            sync_point.arrive_and_wait();
            
            sync_var = local_copy + 1;
            sync_point.arrive_and_wait();
        }
    };

    thread tA(step_by_step); thread tB(step_by_step);
    tA.join(); tB.join();
    cout << "2.3* Синхронне крок-в-крок (1000 ітерацій x 2 потоки): v = " << sync_var << "\n\n";
}

// ==========================================
// ГОЛОВНА ФУНКЦІЯ З МЕНЮ
// ==========================================
int main() {
    int choice = -1;
    
    while (choice != 0) {
        cout << "==========================================\n";
        cout << " МЕНЮ ЛАБОРАТОРНОЇ РОБОТИ\n";
        cout << "==========================================\n";
        cout << "1 - Завдання 1 (Множення матриць)\n";
        cout << "2 - Завдання 2 (Спільна пам'ять та критичні секції)\n";
        cout << "3 - Виконати обидва завдання послідовно\n";
        cout << "0 - Вихід\n";
        cout << "Ваш вибір: ";
        
        cin >> choice;
        
        switch (choice) {
            case 1:
                runMatrixTask();
                break;
            case 2:
                runSharedMemoryTask();
                break;
            case 3:
                runMatrixTask();
                runSharedMemoryTask();
                break;
            case 0:
                cout << "Завершення програми.\n";
                break;
            default:
                cout << "Невірний вибір. Спробуйте ще раз.\n\n";
        }
    }
    
    return 0;
}

