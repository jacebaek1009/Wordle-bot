#include "ex11q1.h"
#include "game.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

char **words;
int *letter_counts;

uint64_t *bs_create_universe(int usize, int *bs_arr_size)
{
    *bs_arr_size = (usize + 63) / 64;
    uint64_t *bitset = (uint64_t *)calloc(*bs_arr_size, sizeof(uint64_t));

    int full = usize / 64;
    for (int i = 0; i < full; i++)
    {
        bitset[i] = ~0UL;
    }

    int left = usize % 64;
    if (left > 0)
    {
        bitset[full] = (1UL << left) - 1;
    }

    return bitset;
}

uint64_t *bs_create_empty(int usize, int *bs_arr_size)
{
    *bs_arr_size = (usize + 63) / 64;
    uint64_t *bitset = (uint64_t *)calloc(*bs_arr_size, sizeof(uint64_t));
    return bitset;
}

void bs_set(uint64_t *bitset, int bit_idx)
{
    int idx = bit_idx / 64;
    int offset = bit_idx % 64;
    bitset[idx] |= (1UL << offset);
}

int bs_get_first(uint64_t *bitset, int bs_array_size)
{
    for (int i = 0; i < bs_array_size; i++)
    {
        if (bitset[i] != 0)
        {
            for (int j = 0; j < 64; j++)
            {
                if (bitset[i] & (1UL << j))
                {
                    return i * 64 + j;
                }
            }
        }
    }
    return -1;
}

void bs_intersect(uint64_t *bs1, const uint64_t *bs2, int bs_array_size)
{
    for (int i = 0; i < bs_array_size; i++)
    {
        bs1[i] &= bs2[i];
    }
}

void bs_remove(uint64_t *bs1, const uint64_t *bs2, int bs_array_size)
{
    for (int i = 0; i < bs_array_size; i++)
    {
        bs1[i] &= ~bs2[i];
    }
}

int wordcmp(const void *a, const void *b)
{
    const char *word_a = *(const char **)a;
    const char *word_b = *(const char **)b;

    int seen_a[26] = {0};
    int rank_a = 0;
    for (int j = 0; j < word_length; j++)
    {
        int letter_idx = word_a[j] - 'a';
        if (!seen_a[letter_idx])
        {
            rank_a += letter_counts[letter_idx];
            seen_a[letter_idx] = 1;
        }
    }

    int seen_b[26] = {0};
    int rank_b = 0;
    for (int j = 0; j < word_length; j++)
    {
        int letter_idx = word_b[j] - 'a';
        if (!seen_b[letter_idx])
        {
            rank_b += letter_counts[letter_idx];
            seen_b[letter_idx] = 1;
        }
    }

    if (rank_a != rank_b)
    {
        return rank_b - rank_a;
    }
    return strcmp(word_a, word_b);
}

int main(int argc, char *argv[])
{

    FILE *input_file = fopen(argv[1], "r");
    game_init(input_file);

    words = (char **)malloc(word_count * sizeof(char *));
    unsigned int seed;
    fscanf(input_file, "%u", &seed);

    for (int i = 0; i < word_count; i++)
    {
        words[i] = (char *)malloc((word_length + 1) * sizeof(char));
        fscanf(input_file, "%s", words[i]);
    }
    fclose(input_file);

    letter_counts = (int *)calloc(26, sizeof(int));
    for (int i = 0; i < word_count; i++)
    {
        int seen[26] = {0};
        for (int j = 0; j < word_length; j++)
        {
            int idx = words[i][j] - 'a';
            if (!seen[idx])
            {
                letter_counts[idx]++;
                seen[idx] = 1;
            }
        }
    }

    qsort(words, word_count, sizeof(char *), wordcmp);

    int bs_size;
    uint64_t **S = (uint64_t **)malloc(26 * sizeof(uint64_t *));
    uint64_t ***T = (uint64_t ***)malloc(26 * sizeof(uint64_t **));

    for (int L = 0; L < 26; L++)
    {
        S[L] = bs_create_empty(word_count, &bs_size);
        T[L] = (uint64_t **)malloc(word_length * sizeof(uint64_t *));
        for (int i = 0; i < word_length; i++)
        {
            T[L][i] = bs_create_empty(word_count, &bs_size);
        }
    }

    for (int w = 0; w < word_count; w++)
    {
        for (int p = 0; p < word_length; p++)
        {
            int idx = words[w][p] - 'a';
            bs_set(S[idx], w);
            bs_set(T[idx][p], w);
        }
    }

    uint64_t *G = bs_create_universe(word_count, &bs_size);

    FILE *output_file = fopen(argv[2], "w");

    char result[100];
    int done = 0;

    while (!done)
    {
        int g = bs_get_first(G, bs_size);

        const char *guess = words[g];
        fprintf(output_file, "%s\n", guess);

        done = 1;
        for (int i = 0; i < word_length; i++)
        {
            if (result[i] != 'G')
            {
                done = 0;
                break;
            }
        }

        if (done)
        {
            break;
        }

        for (int i = 0; i < word_length; i++)
        {
            int idx = guess[i] - 'a';

            if (result[i] == 'G')
            {
                bs_intersect(G, T[idx][i], bs_size);
            }
            else if (result[i] == 'Y')
            {
                bs_intersect(G, S[idx], bs_size);
                bs_remove(G, T[idx][i], bs_size);
            }
            else
            {
                bs_remove(G, S[idx], bs_size);
            }
        }
    }

    fclose(output_file);

    for (int i = 0; i < word_count; i++)
    {
        free(words[i]);
    }
    free(words);
    free(letter_counts);
    free(G);
    for (int L = 0; L < 26; L++)
    {
        free(S[L]);
        for (int i = 0; i < word_length; i++)
        {
            free(T[L][i]);
        }
        free(T[L]);
    }
    free(S);
    free(T);

    return 0;
}