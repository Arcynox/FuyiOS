# Indicador de sesión local. Conserva el indicador de privilegios y el nombre del host.
if [[ $- == *i* && $TERM != dumb && -z $SSH_CONNECTION && -z $NO_COLOR ]]; then
    PROMPT_DIRTRIM=3
    PS1='\[\e]0;\u@\h · \w\a\]\[\e[1;36m\]\u@\h\[\e[0m\]  \[\e[1;34m\]\w\[\e[0m\]  \[\e[1;32m\]\$\[\e[0m\] '
fi
