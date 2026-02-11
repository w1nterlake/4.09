#include <cstdio>
#include <pthread.h>
#include <cstring>
#include <cstdlib>
#include <cmath>



struct Args{
    int tid;
    int p;
    int indx;
    int size;
    double *arr;
    int n;
    int count;
    double time;
};



template<typename T>
void sinc(int p, T* a, int n){
    static pthread_mutex_t t = PTHREAD_MUTEX_INITIALIZER;
    static pthread_cond_t c_in = PTHREAD_COND_INITIALIZER;
    static pthread_cond_t c_out = PTHREAD_COND_INITIALIZER;
    static T* res = nullptr;
    static int t_in = 0;
    static int t_out = 0;

    if(p <= 1){
        return;
    }
    pthread_mutex_lock(&t);
    if(res == nullptr){
        res = a;
    }
    else{
        for(int i = 0; i < n; i++){
            res[i] += a[i];
        }
    }
    t_in++;

    if(t_in < p){
        while(t_in < p){
            pthread_cond_wait(&c_in, &t);
        }
    }
    else{
        t_out = 0; 
        pthread_cond_broadcast(&c_in);
    }


    if(a != res){
        for(int i = 0; i < n; i++){
            a[i] = res[i];
        }
    }
    else{
        res = nullptr;
    }
    t_out++;

    if(t_out < p){
        while(t_out < p){
            pthread_cond_wait(&c_out, &t);
        }
    }
    else{
        t_in = 0;
        pthread_cond_broadcast(&c_out);
    }

    pthread_mutex_unlock(&t);

    return;
}



void* func(void* arg){
    static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
    static pthread_mutex_t mt = PTHREAD_MUTEX_INITIALIZER;
    Args* tmp = (Args*) arg;    
    double num[4];
    int count = 0;
    double* a = tmp->arr;
    tmp->time = clock();
    int k_from = tmp->indx;
    int k_to = tmp->indx + tmp->size;
    bool flag;
    int num_last1, num_last2;
    int num_first;
    
    if(k_from < 1){
        k_from = 1;
        flag = true;
        num_first = a[0];
    }
    else{
        flag = false;
        num_first = a[k_from - 1];
    }
    if(k_to + 3 > tmp->n){
        k_to = tmp->n - 2;
        num_last1 = a[tmp->n - 2];
        num_last2 = a[tmp->n - 1];
    }
    else{
        num_last1 = a[k_to];
        num_last2 = a[k_to + 1];
    }

    int size = k_to -  k_from;

    
    


    sinc<int>(tmp->p, NULL, 1);
    int i = k_from;

    if(size > 2){
        int i = k_from;
        num[0] = num_first;
        for(int j = 1; j < 4; j++){
            if(flag){
                num[j] = a[j];
            }
            else{
                num[j] = a[k_from - 1 + j];
            }
        }
        for(; i < k_to - 2; i++){
            double sum = 1;
            for(int k = 0; k < 4; k++){
                sum *= num[k];
            }
            a[i] = pow(sum, 0.25);
            num[0] = num[1];
            num[1] = num[2];
            num[2] = num[3];
            num[3] = a[i + 3];
        }
        double s = 1;
        num[3] = num_last1;
        for(int k = 0; k < 4; k++){
            s *= num[k];
        }
        a[i] = pow(s, 0.25); 
        i++;
        num[0] = num[1];
        num[1] = num[2];
        num[2] = num[3];
        num[3] = num_last2;
        s = 1;
        for(int k = 0; k < 4; k++){
            s *= num[k];
        }
        a[i] = pow(s, 0.25);
    }
    else if(size == 2){
        int i = k_from;
        num[0] = num_first;
        for(int j = 1; j < 4; j++){
            if(flag){
                num[j] = a[j];
            }
            else{
                num[j] = a[k_from - 1 + j];
            }
        }
        double s = 1;
        num[3] = num_last1;
        for(int k = 0; k < 4; k++){
            s *= num[k];
        }
        a[i] = pow(s, 0.25); 
        i++;
        num[0] = num[1];
        num[1] = num[2];
        num[2] = num[3];
        num[3] = num_last2;
        s = 1;
        for(int k = 0; k < 4; k++){
            s *= num[k];
        }
        a[i] = pow(s, 0.25);
    }
    else if(size == 1){
        i = k_from;
        num[0] = num_first;
        for(int j = 1; j < 4; j++){
            if(flag){
                num[j] = a[j];
            }
            else{
                num[j] = a[k_from - 1 + j];
            }
        }
        double s = 1;
        num[2] = num_last1;
        num[3] = num_last2;
        for(int k = 0; k < 4; k++){
            s *= num[k];
        }
        a[i] = pow(s, 0.25);
    }




    tmp->time = (clock() - tmp->time) / CLOCKS_PER_SEC;



    pthread_mutex_lock(&mtx);
    printf("thread num = %d, time = %lf\n", tmp->tid, tmp->time);
    pthread_mutex_unlock(&mtx);

    return NULL;

}



int main(int argc, char* argv[]){
    int n = atoi(argv[2]);
    int p = atoi(argv[1]) - 1;
    pthread_t* th = (pthread_t*)malloc(p * sizeof(pthread_t));
    FILE* fin = fopen(argv[3], "r");
    double *arr = (double*)malloc(n * sizeof(double));
    for(int i = 0; i < n; i++){
        fscanf(fin, "%lf", arr + i);
    }
    int m1 = n % p;
    int m2 = n / p;
    int size_1, size_2;
    size_1 = m2 + 1;
    size_2 = m2;
    Args* args = (Args*)malloc(p * sizeof(Args));
    for(int i = 0; i < m1; i++){
        args[i].tid = i;
        args[i].p = p;
        args[i].arr = arr;
        args[i].indx = i * size_1;
        args[i].n = n;
        args[i].size = size_1; 
        args[i].count = 0;
    }
    for(int i = 0; i < p - m1; i++){
        args[i + m1].tid = i + m1;
        args[i + m1].n = n;
        args[i + m1].p = p;
        args[i + m1].arr = arr;
        args[i + m1].indx = i * size_2 + m1 * size_1;
        args[i + m1].size = size_2;
        args[i + m1].count = 0;
    }

    for(int i = 0; i < p; i++){
        pthread_create(th + i, NULL, func, (void*)(args + i));
    }

    for(int i = 0; i < p; i++){
        pthread_join(th[i], NULL);
    }
    printf("RESULT %d: ", p + 1);
    for(int i = 0; i < n; i++){
        printf("%lf, ", arr[i]);
    }


    free(args);
    free(arr);
    free(th);
    fclose(fin);
    return 0;
}