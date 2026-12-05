#include <stdio.h>
#include <stdlib.h>
#include <curl/curl.h>

size_t write_data(void *ptr, size_t size, size_t nmemb, FILE *stream) {
    return fwrite(ptr, size, nmemb, stream);
}

// Progress callback function for libcurl
int progress_callback(void *clientp, curl_off_t dltotal, curl_off_t dlnow,
                      curl_off_t ultotal, curl_off_t ulnow) {
    (void)clientp; // Unused
    (void)ultotal; // Unused
    (void)ulnow;   // Unused

    if (dltotal > 0) {
        int width = 30;
        double ratio = (double)dlnow / (double)dltotal;
        int filled = (int)(ratio * width);

        printf("\r[");
        for (int i = 0; i < width; i++) {
            putchar(i < filled ? '#' : '-');
        }
        printf("] %3d%% (%.2f / %.2f MB)",
               (int)(ratio * 100),
               dlnow / (1024.0 * 1024.0),
               dltotal / (1024.0 * 1024.0));
    } else if (dlnow > 0) {
        // Fallback if the server doesn't send a Content-Length header
        printf("\rDownloading... %.2f MB", dlnow / (1024.0 * 1024.0));
    }

    fflush(stdout);
    return 0; // Return 0 to continue; non-zero aborts the transfer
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
    curl_easy_setopt(curl, CURLOPT_FAILONERROR, 1L);

    // Enable the progress meter and set the callback
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, progress_callback);

    res = curl_easy_perform(curl);

    // Move to a new line after the progress bar finishes
    printf("\n");

    if (res != CURLE_OK) {
        fprintf(stderr, "Download failed: %s\n", curl_easy_strerror(res));
        fclose(fp);
        remove(outfilename);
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
