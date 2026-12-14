#include <iostream>
#include <pthread.h>

using namespace std;

// Thread tarafından çalıştırılacak fonksiyon
void* threadFunction(void* arg)
{
    cout << "Pthreads basariyla calisiyor!" << endl;
    return nullptr;
}

int main()
{
    pthread_t thread;

    // Yeni thread oluştur
    int result = pthread_create(
        &thread, nullptr, threadFunction, nullptr
    );

    if (result != 0)
    {
        cerr << "Thread olusturulamadi!" << endl;
        return 1;
    }

    // Thread'in tamamlanmasını bekle
    pthread_join(thread, nullptr);

    cout << "Test basariyla tamamlandi." << endl;

    return 0;
}