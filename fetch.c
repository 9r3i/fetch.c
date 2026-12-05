#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>

size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    return fwrite(ptr, size, nmemb, stream);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <URL> [output_file]\n", argv[0]);
        return 1;
    }

    const char *url = argv[1];
    const char *outfilename = (argc >= 3) ? argv[2] : "downloaded_file";

    CURL *curl;
    FILE *fp;
    CURLcode res;

    curl_global_init(CURL_GLOBAL_DEFAULT);
    curl = curl_easy_init();

    if (!curl) {
        fprintf(stderr, "Failed to initialize libcurl\n");
        curl_global_cleanup();
        return 1;
    }

    fp = fopen(outfilename, "wb");
    if (!fp) {
        perror("Failed to open output file");
        curl_easy_cleanup(curl);
        curl_global_cleanup();
        return 1;
    }

    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_data);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, fp);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L); // Fail on HTTP 4xx/5xx errors

    res = curl_easy_perform(curl);

    if (res != CURLE_OK) {
        fprintf(stderr, "Download failed: %s\n", curl_easy_strerror(res));
        fclose(fp);
        remove(outfilename); // Clean up empty/partial file on failure
        curl_easy_cleanup(curl);
        curl_global_cleanup();
        return 1;
    }

    printf("Saved to %s\n", outfilename);

    fclose(fp);
    curl_easy_cleanup(curl);
    curl_global_cleanup();
    return 0;
}
