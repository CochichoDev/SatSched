#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cJSON.h"
#include "types.h"

void parse_JSON(const char *pathJSON, Partitions *parts) {
    char *jsonBuffer;

    FILE *jsonFile = fopen(pathJSON, "r");
    if ( !jsonFile ) {
        perror("Error opening JSON config file");
        exit(-1);
    }

    fseek(jsonFile, 0, SEEK_END);
    size_t sizeJSON = ftell(jsonFile);
    jsonBuffer = malloc(sizeJSON + 1);       // Allocate a buffer necessary for the whole file plus termination character
    fseek(jsonFile, 0, SEEK_SET);
    
    fread(jsonBuffer, sizeof(char), sizeJSON, jsonFile);
    fclose(jsonFile);

    jsonBuffer[sizeJSON] = '\0';

    cJSON *parsedData = cJSON_Parse(jsonBuffer);
    free(jsonBuffer);
    if ( parsedData == NULL ) {
        const char *errorMsg = cJSON_GetErrorPtr();
        if ( errorMsg != NULL ) {
            printf("cJSON Error: %s\n", errorMsg);
        }
        return;
    }
    
    const cJSON *system = cJSON_GetObjectItem(parsedData, "system");
    if ( cJSON_IsString(system) && system->valuestring != NULL ) {
        printf("System: %s\n", system->valuestring);
    }
    const cJSON *freq = cJSON_GetObjectItem(parsedData, "freq");
    if ( cJSON_IsNumber(freq) ) {
        parts->freq = freq->valuedouble;
        printf("Frequency: %f\n", parts->freq);
    }
    const cJSON *period = cJSON_GetObjectItem(parsedData, "period");
    if ( cJSON_IsNumber(period) ) {
        parts->period = period->valuedouble;
        printf("period: %f\n", parts->period);
    }
    const cJSON *partitions = cJSON_GetObjectItem(parsedData, "partitions");
    const cJSON *partition = NULL;
    if ( cJSON_IsArray(partitions) ) {
        printf("Partitions:\n");

        cJSON_ArrayForEach(partition, partitions) {
            parts->partitions = realloc(parts->partitions, sizeof(Partition)*(parts->num+1));
            parts->partitions[parts->num].func = NULL;
            const cJSON *id = cJSON_GetObjectItem(partition, "id");
            if ( cJSON_IsNumber(id) ) {
                parts->partitions[parts->num].id = id->valueint;
                printf("ID: %ld\n", parts->partitions[parts->num].id);
            }
            const cJSON *function = cJSON_GetObjectItem(partition, "function");
            if ( cJSON_IsArray(function) ) {
                const cJSON *string;
                size_t num = 0;
                printf("Function: \n");
                cJSON_ArrayForEach(string, function) {
                    parts->partitions[parts->num].func = realloc(
                        parts->partitions[parts->num].func, (num+2)*sizeof(char*));
                        
                    if ( cJSON_IsString(string) ) {
                        parts->partitions[parts->num].func[num] = malloc(strlen(string->valuestring) + 1);
                        strcpy(parts->partitions[parts->num].func[num], string->valuestring);
                        printf("%s ", parts->partitions[parts->num].func[num]);
                    }
                    num++;
                }
                parts->partitions[parts->num].func[num] = NULL;
            
                printf("\n");
            }
            const cJSON *path = cJSON_GetObjectItem(partition, "path");
            if ( cJSON_IsString(path) ) {
                parts->partitions[parts->num].path = malloc(strlen(path->valuestring) + 1);
                strcpy(parts->partitions[parts->num].path, path->valuestring);
                printf("Path: %s\n", parts->partitions[parts->num].path);
            }
            const cJSON *load = cJSON_GetObjectItem(partition, "load");
            if ( cJSON_IsNumber(load) ) {
                parts->partitions[parts->num].load = load->valueint;
                printf("Load: %d%%\n", parts->partitions[parts->num].load);
            }
            parts->num++;
        }
    }
    cJSON_Delete(parsedData);
}
