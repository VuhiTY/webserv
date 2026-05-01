MS = $(shell find ./ -name \*.cpp)

SRCS = $(MS)

CC = c++
RM = rm -rf
NAME = webserv

CFLAGS = -Wall -Wextra -std=c++98 -g3

OBJECT = $(SRCS:.cpp=.o)

all: $(NAME)

$(NAME): $(OBJECT)
	@$(CC) $(CFLAGS) -o $(NAME) $(OBJECT)
	@echo "\033[1;38;2;178;255;255m✨​ Everything is compiled hihihi!!! 🎶\n\033[2;38;2;178;255;255mTry to have a great time lmao\033[0m"

%.o: %.cpp
	@echo "\033[1;31mCO\033[1;38;5;215mMP\033[1;33mIL\033[1;32mIN\033[1;34mG N\033[1;36mYA\033[1;35m :3 \033[1;38;5;199m$<\033[0m"
	@$(CC) $(CFLAGS) -I./inc -c $< -o $@

clean:
	@$(RM) $(OBJECT)
	@$(RM) leaks.log
	@echo "\033[1;38;5;117mStarting to clean...​\033[0m"
	@echo "\033[1;38;5;219mAlmost there...?​\033[0m"

fclean:	clean
	@$(RM) $(NAME)
	@echo "\033[1;35m🧹Poof all gone !!!!💨​\033[0m"

sclean:	fclean
	@$(RM) ./Data/database/upload_*
	@find ./Data/database/ -mindepth 1 ! -name 'stay_here*' -exec rm -rf {} +
	@find ./Data/sys/memory/ -mindepth 1 ! -name 'stay_here*' -exec rm -rf {} +
	@echo "\033[1;31m🤠Even the baby uploads !!!!!!!!👶​\033[0m"

leak: re
	@echo "\033[1;35mEntering the super dangerous zone 😎\n​\033[0m"
	@valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes --track-origins=yes --log-file="leaks.log" ./$(NAME) 
	@echo "\033[1;31m\nWowie what a dangerous​🥵​\033[0m"

re: fclean all

.PHONY: all clean fclean re