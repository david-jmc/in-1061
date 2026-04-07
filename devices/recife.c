#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <curl/curl.h>
#include <cjson/cJSON.h>

typedef struct {
    double soma_chuva;
    int total_estacoes;
    char ultima_leitura[30];
} AgregadorCidade;

struct Buffer {
    char *data;
    size_t size;
};

// Callback para o CURL acumular os dados
// https://curl.se/libcurl/c/getinmemory.html
static size_t write_cb(void *ptr, size_t size, size_t nmemb, void *userp) {
    size_t realsize = size * nmemb;
    struct Buffer *mem = (struct Buffer *)userp;
    char *ptr_realloc = realloc(mem->data, mem->size + realsize + 1);
    if (!ptr_realloc) return 0;
    mem->data = ptr_realloc;
    memcpy(&(mem->data[mem->size]), ptr, realsize);
    mem->size += realsize;
    mem->data[mem->size] = 0;
    return realsize;
}

// Camada de percepção (sensoriamento), sendo virtual
// Em vez de um pino GPIO ler um sensor de chuva, lê a API da APAC.
// Função que faz o download dos dados
char* fetch_payload(const char *url) {
    CURL *curl = curl_easy_init();
    if (!curl) return NULL;

    struct Buffer chunk = { .data = malloc(1), .size = 0 };
    chunk.data[0] = '\0';

    // Camada de Rede (Obtendo dados da rede)
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        free(chunk.data);
        return NULL;
    }
    return chunk.data;
}

// Camada de Aplicação processa os dados (payload) para gerar informação, tomar uma decisão ou exibir dados
// Lógica de processamento e média
// https://github.com/DaveGamble/cJSON
void calcular_media_recife(const char *raw_json) {
    cJSON *root = cJSON_Parse(raw_json);
    if (!root) return;

    AgregadorCidade recife = { .soma_chuva = 0.0, .total_estacoes = 0 };
    memset(recife.ultima_leitura, 0, 30);
    cJSON *entry;

    cJSON_ArrayForEach(entry, root) {
        cJSON *dados_raw = cJSON_GetObjectItem(entry, "Dados_completos");
        if (!cJSON_IsString(dados_raw)) continue;

        cJSON *inner = cJSON_Parse(dados_raw->valuestring);
        if (!inner) continue;

        cJSON *city = cJSON_GetObjectItem(inner, "cidade");
        if (city && strcmp(city->valuestring, "RECIFE") == 0) {
            cJSON *chuva = cJSON_GetObjectItem(inner, "chuva");
            cJSON *data_hora = cJSON_GetObjectItem(inner, "dataHora");

            if (chuva) {
                recife.soma_chuva += chuva->valuedouble;
                recife.total_estacoes++;
                if (data_hora && (strcmp(data_hora->valuestring, recife.ultima_leitura) > 0)) {
                    strncpy(recife.ultima_leitura, data_hora->valuestring, 29);
                }
            }
        }
        cJSON_Delete(inner);
    }

    if (recife.total_estacoes > 0) {
        printf("\n--- CONSOLIDADO DASHBOARD ---");
        printf("\nCidade:    RECIFE");
        printf("\nMédia:     %.2f mm", recife.soma_chuva / recife.total_estacoes);
        printf("\nSensores:  %d ativos", recife.total_estacoes);
        printf("\nTimestamp: %s", recife.ultima_leitura);
        printf("\n-----------------------------\n");
    } else {
        printf("\n(!) Sem dados para Recife agora.\n");
    }
    cJSON_Delete(root);
}

// O "Ciclo de Vida" do dispositivo IoT
void ciclo_de_leitura() {
    const char *url = "http://dados.apac.pe.gov.br:41120/cemaden/";
    time_t agora = time(NULL);
    struct tm *t = localtime(&agora);

    printf("\n[%02d:%02d:%02d] >> Acordando dispositivo...", t->tm_hour, t->tm_min, t->tm_sec);

    char *payload = fetch_payload(url); // Coleta (Sensoriamento)
    if (payload) {
        calcular_media_recife(payload); // Processamento
        free(payload);
        printf(">> Ciclo finalizado. Entrando em modo sleep.\n");
    } else {
        printf(">> Erro na coleta. Tentando novamente depois...\n");
    }
}

int main(void) {
    const int INTERVALO_SLEEP = 5; // 5 segundos

    curl_global_init(CURL_GLOBAL_ALL);

    printf("INICIANDO SENSOR VIRTUAL (RECIFE)\n");
    printf("Configurado para ciclos de %d segundos.\n", INTERVALO_SLEEP);

    while (1) {
        ciclo_de_leitura();
        sleep(INTERVALO_SLEEP);
    }

    curl_global_cleanup();
    return 0;
}