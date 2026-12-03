#makefile for chatClient
CCompiler = gcc
CFLAGS = -Wall -Wextra -I../Common/inc -Iinc

SRC = src
INC = inc
OBJ = obj

TARGETPROGRAM = ../chat-client/bin/chat-client


#remember to add adtl src, header and obj files here as needed
SOURCES = $(SRC)/chatClient.c ../Common/src/userInterface.c
HEADERS = $(INC)/chatClient.h ../Common/inc/common.h ../Common/inc/userInterface.h
OBJECTS = $(OBJ)/chatClient.o $(OBJ)/userInterface.o


$(TARGETPROGRAM): $(OBJECTS)
	@mkdir -p ../chat-client/bin
	$(CCompiler) $(CFLAGS) -o $(TARGETPROGRAM) $(OBJECTS)


#compilation of the object files. add additional object files here as needed
$(OBJ)/chatClient.o: $(SRC)/chatClient.c $(INC)/chatClient.h
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c $(SRC)/chatClient.c -o $(OBJ)/chatClient.o

$(OBJ)/userInterface.o: ../Common/src/userInterface.c ../Common/inc/userInterface.h ../Common/inc/common.h
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c ../Common/src/userInterface.c -o $(OBJ)/userInterface.o

clean:
	rm -rf obj bin
	rm -f ../chat-client/bin/chat-client

.PHONY: all clean