#include <iostream>
#include <pthread.h>
#include <vector>
#include <random>
#include <chrono>
#include <cstdlib>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <iomanip>
#include <thread>

using namespace std;

// Programin toplam CPU zamanini milisaniye olarak hesaplar
double get_cpu_time_ms()
{
    FILETIME creation, exit_time, kernel, user;

    if (!GetProcessTimes(
            GetCurrentProcess(),
            &creation,
            &exit_time,
            &kernel,
            &user))
    {
        cerr << "CPU zamani olculemedi!" << endl;
        exit(EXIT_FAILURE);
    }

    ULARGE_INTEGER kernel_time, user_time;

    kernel_time.LowPart = kernel.dwLowDateTime;
    kernel_time.HighPart = kernel.dwHighDateTime;

    user_time.LowPart = user.dwLowDateTime;
    user_time.HighPart = user.dwHighDateTime;

    return (kernel_time.QuadPart +
            user_time.QuadPart) / 10000.0;
}
// Global degiskenler
vector<int> A;

int thread_count = 4;
int barrier_count = 0;

long long global_sum = 0;

// Barrier sayaci ve global toplam icin mutexler
pthread_mutex_t barrier_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t sum_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t barrier_cond = PTHREAD_COND_INITIALIZER;
// Her thread'in islem yapacagi dizi araligi
struct ThreadData
{
    size_t start;
    size_t end;
};


// Tek kullanimlik barrier mekanizmasidir.
// Tum thread'ler Faz 1'i tamamlamadan Faz 2 baslayamaz.
void barrier_wait()
{
    // Ortak sayaci mutex ile koru
    pthread_mutex_lock(&barrier_mutex);

    barrier_count++;

    // Son gelen thread kontrolu
    if (barrier_count == thread_count)
    {
        // Bekleyen tum thread'leri uyandir
        pthread_cond_broadcast(&barrier_cond);
    }
    else
    {
        // Tum thread'ler gelene kadar uyuyarak bekle
        while (barrier_count < thread_count)
        {
            pthread_cond_wait(
                &barrier_cond,
                &barrier_mutex
            );
        }
    }

    pthread_mutex_unlock(&barrier_mutex);
}
// Thread tarafindan calistirilacak fonksiyon
void* thread_function(void* arg)
{
    ThreadData* data =
        static_cast<ThreadData*>(arg);

    // FAZ 1: Elemanlarin karesini hesapla
    for (size_t i = data->start; i < data->end; i++)
    {
        A[i] = A[i] * A[i];
    }

    // Tum thread'lerin Faz 1'i bitirmesini bekle
    barrier_wait();

    // FAZ 2: Kismi toplam hesapla
    long long local_sum = 0;

    for (size_t i = data->start; i < data->end; i++)
    {
        local_sum += A[i];
    }

    // Global toplami mutex ile koru
    pthread_mutex_lock(&sum_mutex);
    global_sum += local_sum;
    pthread_mutex_unlock(&sum_mutex);

    return nullptr;
}

int main(int argc, char* argv[])
{
    // Varsayilan dizi boyutu
    size_t array_size = 100000000;

    // Terminalden thread sayisi al
    if (argc > 1)
    {
        thread_count = atoi(argv[1]);
    }

    // Terminalden dizi boyutu al
    if (argc > 2)
    {
        long long value = atoll(argv[2]);

        if (value <= 0 || value > 100000000)
        {
            cerr << "Gecersiz dizi boyutu!" << endl;
            return 1;
        }

        array_size = static_cast<size_t>(value);
    }

    // Gecersiz thread sayisini kontrol et
    if (thread_count <= 0 ||
        thread_count > 256 ||
        static_cast<size_t>(thread_count) > array_size)
    {
        cerr << "Gecersiz thread sayisi!" << endl;
        return 1;
    }

    A.resize(array_size);

    // Tekrarlanabilir rastgele sayilar
    mt19937 generator(42);
    uniform_int_distribution<int> distribution(1, 100);

    long long expected_sum = 0;

    // Diziyi doldur ve referans sonucu hesapla
    for (size_t i = 0; i < array_size; i++)
    {
        A[i] = distribution(generator);
        expected_sum += 1LL * A[i] * A[i];
    }

    vector<pthread_t> threads(thread_count);
    vector<ThreadData> thread_data(thread_count);

    // Sure olcumunu baslat
    auto start_time = chrono::steady_clock::now();
    double cpu_start = get_cpu_time_ms();

    // Diziyi thread'lere paylastir
    for (int i = 0; i < thread_count; i++)
    {
        thread_data[i].start =
            array_size * i / thread_count;

        thread_data[i].end =
            array_size * (i + 1) / thread_count;

        int result = pthread_create(
            &threads[i],
            nullptr,
            thread_function,
            &thread_data[i]
        );

        if (result != 0)
        {
            cerr << "Thread olusturulamadi!" << endl;
            exit(EXIT_FAILURE);
        }
    }

    // Tum thread'lerin tamamlanmasini bekle
    for (int i = 0; i < thread_count; i++)
    {
        pthread_join(threads[i], nullptr);
    }

    // Sure olcumunu bitir
    double cpu_end = get_cpu_time_ms();
    auto end_time = chrono::steady_clock::now();

    double elapsed_ms =
        chrono::duration<double, milli>(
            end_time - start_time
        ).count();

    double cpu_ms = cpu_end - cpu_start;

unsigned int logical_cores =
    thread::hardware_concurrency();

if (logical_cores == 0)
{
    logical_cores = 1;
}

double cpu_usage = 0.0;

if (elapsed_ms > 0)
{
    cpu_usage =
        (cpu_ms / (elapsed_ms * logical_cores))
        * 100.0;
}

    // Sonuclari ekrana yazdir
    cout << "====================================" << endl;
    cout << "CONDITION VARIABLE + MUTEX BARRIER" << endl;
    cout << "====================================" << endl;

    cout << "Dizi boyutu      : " << array_size << endl;
    cout << "Thread sayisi    : " << thread_count << endl;
    cout << "Hesaplanan toplam: " << global_sum << endl;
    cout << "Beklenen toplam  : " << expected_sum << endl;
    cout << "Calisma suresi   : " << elapsed_ms << " ms" << endl;
   cout << fixed << setprecision(4);

cout << "CPU zamani       : "
     << cpu_ms << " ms" << endl;

cout << "CPU kullanimi    : "
     << cpu_usage << " %" << endl;

cout << "Mantiksal cekirdek: "
     << logical_cores << endl;

    bool correct = (global_sum == expected_sum);

    cout << "Dogruluk kontrolu: "
         << (correct ? "BASARILI" : "BASARISIZ")
         << endl;

    cout << "====================================" << endl;
      pthread_cond_destroy(&barrier_cond);
    // Mutex kaynaklarini serbest birak
    pthread_mutex_destroy(&barrier_mutex);
    pthread_mutex_destroy(&sum_mutex);

    return correct ? 0 : 1;
}
