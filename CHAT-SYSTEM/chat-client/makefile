#makefile for chatClient
CCompiler = gcc
CFLAGS = -Wall -Wextra -I../Common/inc -Iinc

SRC = src
INC = inc
OBJ = obj

TARGETPROGRAM = ../chat-client/bin/chat-client


#remember to add adtl src, header and obj files here as needed
SOURCES = $(SRC)/chatClient.c
HEADERS = $(INC)/chatClient.h ../Common/inc/common.h
OBJECTS = $(OBJ)/chatClient.o


$(TARGETPROGRAM): $(OBJECTS)
	@mkdir -p ../chat-client/bin
	$(CCompiler) $(CFLAGS) -o $(TARGETPROGRAM) $(OBJECTS)


#compilation of the object files. add additional object files here as needed
$(OBJ)/chatClient.o: $(SOURCES) $(HEADERS)
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c $(SOURCES) -o $(OBJECTS)

clean:
	rm -rf obj bin
	rm -f ../chat-client/bin/chat-client

.PHONY: all clean