#ifndef __MAIN_H__
#define __MAIN_H__

void		Error(const char* error, ...);
const char*	ReadFile(const char* filename);

extern bool	g_verbose;

#endif /* __MAIN_H__ */
