/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   get_next_line.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: ctrzecik <ctrzecik@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/28 11:47:23 by ctrzecik          #+#    #+#             */
/*   Updated: 2026/11/28 18:12:32 by ctrzecik         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "get_next_line.h"

char	*get_next_line(int fd)
{
	static char	stash[BUFFER_SIZE + 1];
	char		*line;
	char		*temp;
	ssize_t		bytes_read;

	if (fd < 0 || BUFFER_SIZE <= 0)
		return (NULL);
	line = ft_substr(stash, 0, ft_strlen(stash));
	while (line && ft_strchr(line, '\n') < 0)
	{
		bytes_read = read(fd, stash, BUFFER_SIZE);
		if (bytes_read == -1 || (bytes_read == 0 && !ft_strlen(line)))
			return (ft_update_stash(stash, NULL), free(line), NULL);
		if (bytes_read == 0)
			return (ft_update_stash(stash, NULL), line);
		stash[bytes_read] = '\0';
		temp = ft_strjoin(line, stash);
		free(line);
		line = temp;
	}
	if (!line)
		return (ft_update_stash(stash, NULL), NULL);
	ft_update_stash(stash, line + ft_strchr(line, '\n') + 1);
	temp = ft_substr(line, 0, ft_strchr(line, '\n') + 1);
	return (free(line), temp);
}
