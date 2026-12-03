/* Bounded snapshots: keep the previous report until a new file is flushed.
 * Callers provide only their own report paths. No metadata copied to FAT. */
static int report_copy(const char *source,const char *dest){
 int in=safe_open(source,0);struct stat st;
 if(fstat(in,&st) || st.st_size<=0 || st.st_size>526336){close(in);return 1;}
 char pending[PATH_MAX];if(snprintf(pending,sizeof(pending),"%s.pending",dest)>=(int)sizeof(pending)){close(in);return 1;}
 struct stat prior;
 if(lstat(dest,&prior)==0 && (!S_ISREG(prior.st_mode)||prior.st_nlink!=1)){close(in);return 1;}
 int parent=parent_fd(dest);
 int out=open(pending,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC|O_NOFOLLOW,0600);
 if(out<0){close(parent);close(in);return 1;}
 char buffer[4096];off_t left=st.st_size;int ok=1,nonzero=0;
 while(left>0){
  size_t n=left>(off_t)sizeof(buffer)?sizeof(buffer):(size_t)left;
  ssize_t got=read(in,buffer,n);if(got<=0){ok=0;break;}
  for(ssize_t i=0;i<got;i++)if(buffer[i])nonzero=1;
  ssize_t done=0;while(done<got){ssize_t wrote=write(out,buffer+done,(size_t)(got-done));if(wrote<=0){ok=0;break;}done+=wrote;}
  if(!ok)break;
  left-=got;
 }
 if(!nonzero)ok=0;
 if(ok && fsync(out))ok=0;
 close(in);close(out);
 if(ok && rename(pending,dest))ok=0;
 /* Flush this USB filesystem, including FAT allocation and directory updates.
  * Directory fsync semantics vary on the unit's older FAT driver. */
 if(ok && syncfs(parent))ok=0;
 if(!ok)unlink(pending);
 close(parent);return ok?0:1;
}
