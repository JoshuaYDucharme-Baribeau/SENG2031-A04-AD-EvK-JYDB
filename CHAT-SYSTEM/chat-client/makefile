#makefile for chatClient
CCompiler = gcc
CFLAGS = -Wall -Wextra -I../Common/inc -Iinc
LDLIBS = -lncurses -lpthread

SRC = src
INC = inc
OBJ = obj

TARGETPROGRAM = bin/chat-client

#gotta remember to add adtl src, header and obj files here as needed
SOURCES = $(SRC)/chatClient.c ../Common/src/userInterface.c ../Common/src/envelopeUnpacking.c
HEADERS = $(INC)/chatClient.h ../Common/inc/common.h ../Common/inc/userInterface.h
OBJECTS = $(OBJ)/chatClient.o $(OBJ)/userInterface.o $(OBJ)/envelopeUnpacking.o

all: $(TARGETPROGRAM)

$(TARGETPROGRAM): $(OBJECTS)
	@mkdir -p bin
	$(CCompiler) $(CFLAGS) -o $(TARGETPROGRAM) $(OBJECTS) $(LDLIBS)

#compilation of the object files. Gotta add more here later?
$(OBJ)/chatClient.o: $(SRC)/chatClient.c $(HEADERS)
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c $(SRC)/chatClient.c -o $(OBJ)/chatClient.o

$(OBJ)/userInterface.o: ../Common/src/userInterface.c $(HEADERS)
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c ../Common/src/userInterface.c -o $(OBJ)/userInterface.o

$(OBJ)/envelopeUnpacking.o: ../Common/src/envelopeUnpacking.c $(HEADERS)
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c ../Common/src/envelopeUnpacking.c -o $(OBJ)/envelopeUnpacking.o

clean:
	rm -rf $(OBJ) bin

.PHONY: all clean