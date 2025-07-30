#include "../include/rdp_types.h"
#include <openssl/err.h>
#include <openssl/rand.h>
#include <openssl/ssl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


typedef struct {
    SSL_CTX *ssl_ctx;
    SSL *ssl;
    bool tls_enabled;
} rdp_security_t;

int rdp_security_init() {
    SSL_library_init();
    SSL_load_error_strings();
    OpenSSL_add_all_algorithms();
    printf("OpenSSL инициализирован\n");
    return RDP_SUCCESS;
}

rdp_security_t *rdp_security_create() {
    rdp_security_t *security = malloc(sizeof(rdp_security_t));
    if (!security) {
        return NULL;
    }

    memset(security, 0, sizeof(rdp_security_t));
    security->ssl_ctx = SSL_CTX_new(TLS_server_method());

    if (!security->ssl_ctx) {
        printf("Ошибка создания SSL контекста\n");
        free(security);
        return NULL;
    }

    SSL_CTX_set_min_proto_version(security->ssl_ctx, TLS1_2_VERSION);
    return security;
}

void rdp_security_destroy(rdp_security_t *security) {
    if (security) {
        if (security->ssl) {
            SSL_free(security->ssl);
        }
        if (security->ssl_ctx) {
            SSL_CTX_free(security->ssl_ctx);
        }
        free(security);
    }
}

int rdp_security_load_certificates(rdp_security_t *security, const char *cert_file, const char *key_file) {
    if (SSL_CTX_use_certificate_file(security->ssl_ctx, cert_file, SSL_FILETYPE_PEM) <= 0) {
        printf("Ошибка загрузки сертификата: %s\n", cert_file);
        ERR_print_errors_fp(stderr);
        return RDP_ERROR_GENERAL;
    }

    if (SSL_CTX_use_PrivateKey_file(security->ssl_ctx, key_file, SSL_FILETYPE_PEM) <= 0) {
        printf("Ошибка загрузки приватного ключа: %s\n", key_file);
        ERR_print_errors_fp(stderr);
        return RDP_ERROR_GENERAL;
    }

    if (!SSL_CTX_check_private_key(security->ssl_ctx)) {
        printf("Приватный ключ не соответствует сертификату\n");
        return RDP_ERROR_GENERAL;
    }

    printf("Сертификаты загружены успешно\n");
    return RDP_SUCCESS;
}

int rdp_security_enable_tls(rdp_connection_t *conn, rdp_security_t *security) {
    security->ssl = SSL_new(security->ssl_ctx);
    if (!security->ssl) {
        printf("Ошибка создания SSL объекта\n");
        return RDP_ERROR_GENERAL;
    }

    if (SSL_set_fd(security->ssl, conn->socket_fd) != 1) {
        printf("Ошибка привязки SSL к сокету\n");
        return RDP_ERROR_GENERAL;
    }

    int result = SSL_accept(security->ssl);
    if (result <= 0) {
        int ssl_error = SSL_get_error(security->ssl, result);
        printf("Ошибка TLS handshake: %d\n", ssl_error);
        ERR_print_errors_fp(stderr);
        return RDP_ERROR_GENERAL;
    }

    security->tls_enabled = true;
    printf("TLS соединение установлено\n");

    X509 *client_cert = SSL_get_peer_certificate(security->ssl);
    if (client_cert) {
        char *subject = X509_NAME_oneline(X509_get_subject_name(client_cert), 0, 0);
        char *issuer = X509_NAME_oneline(X509_get_issuer_name(client_cert), 0, 0);
        printf("Сертификат клиента:\n");
        printf("  Субъект: %s\n", subject);
        printf("  Издатель: %s\n", issuer);
        OPENSSL_free(subject);
        OPENSSL_free(issuer);
        X509_free(client_cert);
    }

    return RDP_SUCCESS;
}

int rdp_authenticate_user(const char *username, const char *password) {
    printf("Аутентификация пользователя: %s\n", username);

    if ((strcmp(username, "admin") == 0 && strcmp(password, "password") == 0) ||
        (strcmp(username, "user") == 0 && strcmp(password, "123456") == 0)) {
        printf("Аутентификация успешна\n");
        return RDP_SUCCESS;
    }

    printf("Аутентификация не удалась\n");
    return RDP_ERROR_GENERAL;
}

int rdp_generate_session_key(uint8_t *key, size_t key_size) {
    if (RAND_bytes(key, key_size) != 1) {
        printf("Ошибка генерации случайного ключа\n");
        return RDP_ERROR_GENERAL;
    }

    printf("Сгенерирован ключ сессии (%zu байт)\n", key_size);
    return RDP_SUCCESS;
}

int rdp_encrypt_data(const uint8_t *input, size_t input_size, uint8_t *output,
                     size_t *output_size, const uint8_t *key, const uint8_t *iv) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        return RDP_ERROR_GENERAL;
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return RDP_ERROR_GENERAL;
    }

    int len;
    if (EVP_EncryptUpdate(ctx, output, &len, input, input_size) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return RDP_ERROR_GENERAL;
    }

    *output_size = len;

    if (EVP_EncryptFinal_ex(ctx, output + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return RDP_ERROR_GENERAL;
    }

    *output_size += len;
    EVP_CIPHER_CTX_free(ctx);
    return RDP_SUCCESS;
}

int rdp_decrypt_data(const uint8_t *input, size_t input_size, uint8_t *output,
                     size_t *output_size, const uint8_t *key, const uint8_t *iv) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        return RDP_ERROR_GENERAL;
    }

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return RDP_ERROR_GENERAL;
    }

    int len;
    if (EVP_DecryptUpdate(ctx, output, &len, input, input_size) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return RDP_ERROR_GENERAL;
    }

    *output_size = len;

    if (EVP_DecryptFinal_ex(ctx, output + len, &len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return RDP_ERROR_GENERAL;
    }

    *output_size += len;
    EVP_CIPHER_CTX_free(ctx);
    return RDP_SUCCESS;
}
