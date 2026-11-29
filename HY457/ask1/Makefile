CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=199309L

all:
	$(CC) $(CFLAGS) caeser_cipher.c -o part2
	$(CC) $(CFLAGS) stream_cipher.c -o part3
	$(CC) $(CFLAGS) timing_attack.c -o part4
	$(CC) $(CFLAGS) secret_sharing.c -o part5

clean:
	rm -f part2 part3 part4 part5