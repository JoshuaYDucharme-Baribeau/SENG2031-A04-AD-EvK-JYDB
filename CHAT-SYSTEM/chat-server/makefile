#makefile for chat-server
CCompiler = gcc
CFLAGS = -Wall -Wextra -I../Common/inc -Iinc
LDLIBS = -lpthread

SRC = src
INC = inc
OBJ = obj

TARGETPROGRAM = ../chat-server/bin/chat-server


#remember to add adtl src, header and obj files here as needed
SOURCES = $(SRC)/chatServer.c $(SRC)/serverHelpers.c
HEADERS = $(INC)/chatServer.h ../Common/inc/common.h
OBJECTS = $(OBJ)/chatServer.o $(OBJ)/serverHelpers.o

$(TARGETPROGRAM): $(OBJECTS)
	@mkdir -p ../chat-server/bin
	$(CCompiler) $(CFLAGS) -o $(TARGETPROGRAM) $(OBJECTS) $(LDLIBS)


#compilation of the object files. add additional object files here as needed
$(OBJ)/chatServer.o: $(SRC)/chatServer.c $(INC)/chatServer.h
	@mkdir -p $(OBJ)
	$(CCompiler) $(CFLAGS) -c $(SRC)/chatServer.c -o $(OBJ)/chatServer.o

$(OBJ)/serverHelpers.o: $(SRC)/serverHelpers.c $(INC)/chatServer.h
	$(CCompiler) $(CFLAGS) -c $(SRC)/serverHelpers.c -o $(OBJ)/serverHelpers.o

clean:
	rm -rf obj bin
	rm -f ../chat-server/bin/chat-server

.PHONY: all clean