#makefile for chat-server
CCompiler = gcc
CFLAGS = -Wall -Wextra -I../Common/inc -Iinc

SRC = src
INC = inc
OBJ = obj

TARGETPROGRAM = ../chat-server/bin/chat-server


#remember to add adtl src, header and obj files here as needed
SOURCES = $(SRC)/chatServer.c
HEADERS = $(INC)/chatServer.h ../Common/inc/common.h
OBJECTS = $(OBJ)/chatServer.o


$(TARGETPROGRAM): $(OBJECTS)
	@mkdir -p ../chat-server/bin
	$(CCompiler) $(CFLAGS) -o $(TARGETPROGRAM) $(OBJECTS)


#compilation of the object files. add additional object files here as needed
$(OBJ)/chatServer.o: $(SOURCES) $(HEADERS)
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c $(SOURCES) -o $(OBJECTS)

clean:
	rm -rf obj bin
	rm -f ../chat-server/bin/chat-server

.PHONY: all clean