#include "../includes/woody.h"

int	ft_strncmp(const char *s1, const char *s2, size_t n)
{
	size_t			i;
	unsigned char	*str1;
	unsigned char	*str2;

	i = 0;
	str1 = (unsigned char *)s1;
	str2 = (unsigned char *)s2;
	if (n == 0)
		return (0);
	while (i < n)
	{
		if (str1[i] != str2[i] || str1[i] == '\0' || str2[i] == '\0')
			return (str1[i] - str2[i]);
		i++;
	}
	return (0);
}

size_t	ft_strlen(const char *s)
{
	size_t	length;

	length = 0;
	while (s[length])
		length++;
	return (length);
}

int hex_char_to_value(char c)
{
    if (c >= '0' && c <= '9')
        return c - 48;
    if (c >= 'A' && c <= 'F')
        return c - 65 + 10;
    if (c >= 'a' && c <= 'f')
        return c - 97 + 10;
    return -1;
}


bool validate_hex_key(char *str, t_key *key) {
    int i;
    int high;
    int low;

    if (ft_strlen(str) != 16)
        return (false);
    i = 0;
    while (i < 16)
    {
        high = hex_char_to_value(str[i]);
        low = hex_char_to_value(str[i + 1]);
        if (high == -1 || low == -1)
            return (false);
        key->bytes[i / 2] = (high << 4) | low;
        i = i + 2;
    }
    key->provided = true;
    return (true);
}

void parse_args(int ac, char **av, t_woody *w)
{
    int  i;
    bool file_found;

    file_found = false;
    i = 1;
    while (i < ac)
    {
        if (ft_strncmp(av[i], "-k", 3) == 0)
        {
            if (i + 1 >= ac)
                return (write(2, "Error\n", 6), exit(1));
            if (!validate_hex_key(av[i + 1], &w->key))
                return (write(2, "Error\n", 6), exit(1));
            i = i + 2;
            continue;
        }
        if (file_found)
            return (write(2, "Error\n", 6), exit(1));
        w->in.path = av[i];
        file_found = true;
        i = i + 1;
    }
    if (!file_found)
        return (write(2, "Error\n", 6), exit(1));
}