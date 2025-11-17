CC = gcc
CFLAGS = -Wall -g
LIBS = -lpthread

TARGETS = chatd chat-client

all: $(TARGETS)

chatd: chatd.c
	$(CC) $(CFLAGS) -o chatd chatd.c $(LIBS)

chat-client: chat-client.c
	$(CC) $(CFLAGS) -o chat-client chat-client.c $(LIBS)

clean:
	rm -f $(TARGETS) chat.log

.PHONY: all clean