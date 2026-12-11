/* execve, execv and execvp for the arguments in the stack space. Included by
 * twins/exec*.c with F_<name>, SFX, PT (the type of the path), AT (of the
 * argument vector), ET (of the environment vector) and PATHFLAG (SPC_P1 when
 * the path is in the stack space). The frame for the new process is built in
 * the data space as in execve.c.
 */
#define PASTE(a, b) a##b
#define CAT(a, b) PASTE(a, b)
#define N(f) CAT(f, SFX)
#define NU(f) CAT(_, CAT(f, SFX))

extern char * const **_penviron;	/* The default environment. */

#ifdef F_execve
PUBLIC int N(execve)(path, argv, envp)
PT path;
AT argv;
ET envp;
{
  AT ap;
  ET ep;
  char *frame;
  char **vp;
  char *sp;
  size_t argc, frame_size, string_off, n;
  int ov;
  message m;

  ov = 0;
  frame_size = 0;
  string_off = 0;
  argc = 0;

  for (ap = argv; *ap != 0; ap++) {
	n = sizeof(*ap) + strlen(*ap) + 1;
	frame_size += n;
	if (frame_size < n) ov = 1;
	string_off += sizeof(char *);
	argc++;
  }
  for (ep = envp; *ep != 0; ep++) {
	n = sizeof(*ep) + strlen(*ep) + 1;
	frame_size += n;
	if (frame_size < n) ov = 1;
	string_off += sizeof(char *);
  }
  frame_size += sizeof(argc) + 2 * sizeof(char *);
  string_off += sizeof(argc) + 2 * sizeof(char *);
  frame_size = (frame_size + sizeof(char *) - 1) & ~(sizeof(char *) - 1);

  if (ov || frame_size < 3 * sizeof(char *)) {
	errno = E2BIG;
	return -1;
  }
  if ((frame = (char *) sbrk(frame_size)) == (char *) -1) {
	errno = E2BIG;
	return -1;
  }
  *(size_t *) frame = argc;
  vp = (char **) (frame + sizeof(argc));
  sp = frame + string_off;

  for (ap = argv; *ap != 0; ap++) {
	*vp++ = (char *) (sp - frame);
	n = strlen(*ap) + 1;
	memcpy(sp, *ap, n);
	sp += n;
  }
  *vp++ = 0;
  for (ep = envp; *ep != 0; ep++) {
	*vp++ = (char *) (sp - frame);
	n = strlen(*ep) + 1;
	memcpy(sp, *ep, n);
	sp += n;
  }
  *vp++ = 0;
  while (sp < frame + frame_size) *sp++ = 0;

  m.m1_i1 = strlen(path) + 1;
  m.m1_i2 = frame_size;
  m.m1_p1 = (char *) path;
  m.m1_p2 = frame;
  m.m1_i3 = 0;
  m.m1_p3 = 0;

  (void) _syscall_s(MM, EXEC | PATHFLAG, &m);

  (void) sbrk(-frame_size);
  return -1;
}

PUBLIC int NU(execve)(path, argv, envp)
PT path;
AT argv;
ET envp;
{
  return N(execve)(path, argv, envp);
}
#endif

#ifdef F_execv
PUBLIC int N(execv)(path, argv)
PT path;
AT argv;
{
  return execve(path, argv, *_penviron);
}

PUBLIC int NU(execv)(path, argv)
PT path;
AT argv;
{
  return N(execv)(path, argv);
}
#endif

#ifdef F_execvp
PUBLIC int N(execvp)(file, argv)
PT file;
AT argv;
{
  struct stat sb;
  const char *path;
  char *full;
  char *f;
  size_t full_size;
  int err = ENOENT;

  if (strchr(file, '/') != 0 || (path = getenv("PATH")) == 0)
	path = "";

  full_size = strlen(path) + 1 + strlen(file) + 1 + sizeof(char *) - 1;
  full_size &= ~(sizeof(char *) - 1);

  if ((full = (char *) sbrk(full_size)) == (char *) -1) {
	errno = E2BIG;
	return -1;
  }
  do {
	f = full;
	while (*path != 0 && *path != ':') *f++ = *path++;
	if (f > full) *f++ = '/';
	strcpy(f, file);
	if (stat(full, &sb) == -1) continue;
	(void) execve(full, argv, *_penviron);
	if (errno != ENOENT) err = errno;
	if (err != ENOENT && err != EACCES) break;
  } while (*path++ != 0);

  (void) sbrk(-full_size);
  errno = err;
  return -1;
}

PUBLIC int NU(execvp)(file, argv)
PT file;
AT argv;
{
  return N(execvp)(file, argv);
}
#endif
