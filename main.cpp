#include "policies.hpp"
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>
#include <unistd.h>
#include <signal.h>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <limits>
void check(long result,const char* what){if(result==-1) throw std::runtime_error(std::string(what)+": "+strerror(errno));}
int wait_child(pid_t pid){int status; pid_t r; do{r=waitpid(pid,&status,0);}while(r==-1&&errno==EINTR); check(r,"waitpid"); return status;}
int main(int argc,char** argv){
    std::string name="fifo"; size_t n=10; bool verbose=false,quiet=false; int i=1; pid_t child=-1;
    try {
        for(;i<argc;++i){std::string arg=argv[i];
            if(arg=="--"){++i;break;} if(arg.empty()||arg[0]!='-') break;
            if(arg=="-v") verbose=true; else if(arg=="-q") quiet=true;
            else if(arg=="-p"||arg=="-n"){
                if(++i==argc) throw std::runtime_error("Missing option value");
                if(arg=="-p") name=argv[i]; else {std::string s=argv[i]; if(s.empty()||s.find_first_not_of("0123456789")!=std::string::npos) throw std::runtime_error("Invalid allocation"); auto v=std::stoull(s); if(!v||v>std::numeric_limits<size_t>::max()) throw std::runtime_error("Invalid allocation"); n=v;}
            } else throw std::runtime_error("Unknown option: "+arg);
        }
        auto policy=make_policy(name,n); if(!policy||i==argc) throw std::runtime_error("Missing command or invalid policy");
        long page_size=sysconf(_SC_PAGESIZE); if(page_size<=0) throw std::runtime_error("Cannot determine page size");
        child=fork(); check(child,"fork");
        if(child==0){if(ptrace(PTRACE_TRACEME,0,nullptr,nullptr)==-1){perror("PTRACE_TRACEME"); _exit(126);} execvp(argv[i],argv+i); perror("execvp"); _exit(127);}
        int status=wait_child(child); if(!WIFSTOPPED(status)){child=-1; throw std::runtime_error("Target failed to start");}
        check(ptrace(PTRACE_SETOPTIONS,child,nullptr,PTRACE_O_EXITKILL|PTRACE_O_TRACEEXEC),"PTRACE_SETOPTIONS");
        uint64_t refs=0,faults=0; Page previous=0; int deliver=0;
        while(WIFSTOPPED(status)){
            user_regs_struct regs{}; check(ptrace(PTRACE_GETREGS,child,nullptr,&regs),"PTRACE_GETREGS");
#if defined(__x86_64__)
            Page address=regs.rip;
#elif defined(__i386__)
            Page address=regs.eip;
#else
#error x86 Linux required
#endif
            Page page=address/static_cast<Page>(page_size); bool changed=refs==0||page!=previous;
            ++refs; if(policy->access(page)) ++faults;
            if(!quiet&&(verbose||changed)){std::cout<<'['<<refs<<'/'<<faults<<"] At: "<<std::hex<<address; if(changed) std::cout<<" Page: "<<page; std::cout<<std::dec<<'\n';}
            previous=page;
            check(ptrace(PTRACE_SINGLESTEP,child,nullptr,deliver),"PTRACE_SINGLESTEP"); status=wait_child(child); deliver=0;
            if(WIFSTOPPED(status)){
                int sig=WSTOPSIG(status); if(sig!=SIGTRAP) deliver=sig;
                else if((status>>16)==0){siginfo_t info{}; if(ptrace(PTRACE_GETSIGINFO,child,nullptr,&info)==0 && info.si_code<=0) deliver=SIGTRAP;}
            }
        }
        child=-1; std::cout<<"Page Allocation: "<<n<<", RefCount: "<<refs<<", Page Faults: "<<faults<<" ("<<std::fixed<<std::setprecision(4)<<(refs?100.0*faults/refs:0)<<"%)\n";
        return WIFEXITED(status)?WEXITSTATUS(status):128+WTERMSIG(status);
    }catch(const std::exception &e){if(child>0){kill(child,SIGKILL);waitpid(child,nullptr,0);} std::cerr<<e.what()<<"\nUsage: vmtrace [-p fifo|lru|clock|lfu] [-n N] [-v|-q] command [args...]\n";return 1;}
}
