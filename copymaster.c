#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <unistd.h> 
#include <fcntl.h>
#include "options.h"
#include <sys/types.h>
#include <sys/stat.h>


void FatalError(char c, const char* msg, int exit_status);
void PrintCopymasterOptions(struct CopymasterOptions* cpm_options);


int main(int argc, char* argv[])
{
    struct CopymasterOptions cpm_options = ParseCopymasterOptions(argc, argv);
    
    
    //-------------------------------------------------------------------
    // Kontrola hodnot prepinacov
    //-------------------------------------------------------------------
     

    // Vypis hodnot prepinacov odstrante z finalnej verzie
    
    PrintCopymasterOptions(&cpm_options);
    
    //-------------------------------------------------------------------
    // Osetrenie prepinacov pred kopirovanim
    //-------------------------------------------------------------------
    
    //STRTIME FORMAT DIRECTORY NA DATUM A CAS

    if (cpm_options.fast && cpm_options.slow) {
        fprintf(stderr, "CHYBA PREPINACOV\n"); 
        exit(EXIT_FAILURE);
    }

     if (cpm_options.create && cpm_options.overwrite) {
        fprintf(stderr, "CHYBA PREPINACOV\n"); 
        exit(EXIT_FAILURE);
    }
    // TODO Nezabudnut dalsie kontroly kombinacii prepinacov ...
    if(cpm_options.create){
        if(cpm_options.create_mode < 1 || cpm_options.create_mode > 777){
        printf("ZLE PRAVA\n");
		return 23;}
    }
    if(cpm_options.chmod){
        if(cpm_options.chmod_mode < 1 || cpm_options.chmod_mode > 777){
        printf("ZLE PRAVA\n");
		return 34;}
    }
    //-------------------------------------------------------------------
    // Kopirovanie suborov
    //-------------------------------------------------------------------
       int infile, outfile;


        if (access(cpm_options.infile, F_OK)==(-1)){
                perror("SUBOR NEEXISTUJE\n");
                if(cpm_options.create){
                    return 23;}
                if(cpm_options.append)
                    return 22;
                if(cpm_options.lseek)
                    return 33;
                if(cpm_options.link)
                    return 30;
                else
                    return 21;  
        }

        if (access(cpm_options.outfile, F_OK)==(-1) && !cpm_options.create){
            if(cpm_options.overwrite){
                perror("SUBOR NEEXISTUJE\n");
                return 24;
            }
                
            if(cpm_options.append){
                perror("SUBOR NEEXISTUJE\n");
                return 22;
            }
                
        }

        if (access(cpm_options.infile, F_OK)==(-1)){
            perror("INA CHYBA\n");
            if(cpm_options.overwrite)
                    return 24; 
            if(cpm_options.inode)
                    return 27;
        }

        if ((access(cpm_options.outfile, F_OK) == 0) && (access(cpm_options.outfile, W_OK) == (-1))){
            perror("INA CHYBA\n");
            if(cpm_options.create){
                    return 23;}
            if(cpm_options.overwrite)
                    return 24;
            if(cpm_options.append)
                    return 22;
            if(cpm_options.delete_opt)
                    return 26;
            if(cpm_options.chmod)
                    return 34;  
            if(cpm_options.truncate)
                    return 31;     
            else
                return 21;  
        }
        if ((access(cpm_options.outfile, F_OK) == 0)) {
            if(cpm_options.create){
                perror("SUBOR EXISTUJE\n");
                    return 23;}
        }

        if(cpm_options.link){
            if((access(cpm_options.outfile, F_OK) == 0)){
                perror("VYSTUPNY SUBOR UZ EXISTUJE");
                return 30;
            }
            else{
                link(cpm_options.infile, cpm_options.outfile);
                return 0;
            }
        }
        struct stat s;
        stat(cpm_options.infile,&s);
        size_t velkost_infile = s.st_size;
        //printf("size inf = %ld\n",velkost_infile);

        if(cpm_options.inode){
            if(cpm_options.inode_number !=s.st_ino){
                perror("ZLY INODE\n");
                return 27;
            }
        }

        int flag = O_CREAT | O_TRUNC;
        if(cpm_options.create){
		    flag = O_CREAT | O_EXCL;}
        if(cpm_options.overwrite)
            flag =  O_TRUNC;
        if(cpm_options.append)
            flag =  O_APPEND;
        if(cpm_options.lseek)
		    flag = O_CREAT;

        mode_t mode = s.st_mode;
        if(cpm_options.create){
        mode = cpm_options.create_mode;   
        }
       
        infile = open(cpm_options.infile, O_RDONLY);
        outfile = open(cpm_options.outfile, O_WRONLY | flag , mode);

        if(cpm_options.lseek){
            lseek(infile, cpm_options.lseek_options.pos1, SEEK_SET);
		    lseek(outfile, cpm_options.lseek_options.pos2, cpm_options.lseek_options.x);
            if((cpm_options.lseek_options.pos1 + cpm_options.lseek_options.num ) > velkost_infile ){
                 printf("CHYBA POZICIE infile");
                 return 33;
            }
             if((cpm_options.lseek_options.pos2 + cpm_options.lseek_options.num ) > velkost_infile){
                 printf("CHYBA POZICIE outfile");
                 return 33;
            }
            if(velkost_infile<cpm_options.lseek_options.num){
                printf("INA CHYBA");
                return 33;
            }
            velkost_infile = cpm_options.lseek_options.num; 
        }

        if(cpm_options.fast){
            char* buffer = (char*)malloc(velkost_infile * sizeof(char)); 
            read(infile,buffer,velkost_infile);
            write(outfile,buffer,velkost_infile);
            free(buffer); 
        }
        else{
            char buff;
            for(size_t i =0; i<velkost_infile;i++){
                read(infile,&buff,1);
                write(outfile,&buff,1);
            }
        }
       if(cpm_options.delete_opt){
            remove(cpm_options.infile);
            if (access(cpm_options.infile, F_OK)==(0)){
                perror("SUBOR NEBOL ZMAZANY");
                return  26;
            }
       }
        if(cpm_options.chmod){
            chmod(cpm_options.outfile,cpm_options.chmod_mode);
        }
        if(cpm_options.truncate){
            if(cpm_options.truncate_size < 0){
                perror("ZAPORNA VELKOST");
                return 31;
            }
            else{
                truncate(cpm_options.infile,cpm_options.truncate_size);
            }
        }

        close(infile);
        close(outfile);
    // TODO Implementovat kopirovanie suborov
    
    // cpm_options.infile
    // cpm_options.outfile
    //cigani pomhali
    //-------------------------------------------------------------------
    // Vypis adresara
    //-------------------------------------------------------------------
    
    if (cpm_options.directory) {
        // TODO Implementovat vypis adresara
    }
        
    //-------------------------------------------------------------------
    // Osetrenie prepinacov po kopirovani
    //-------------------------------------------------------------------
    
    // TODO Implementovat osetrenie prepinacov po kopirovani
    
    return 0;
}


void FatalError(char c, const char* msg, int exit_status)
{
    fprintf(stderr, "%c:%d\n", c, errno); 
    fprintf(stderr, "%c:%s\n", c, strerror(errno));
    fprintf(stderr, "%c:%s\n", c, msg);
    exit(exit_status);
}

void PrintCopymasterOptions(struct CopymasterOptions* cpm_options)
{
    if (cpm_options == 0)
        return;
    
    printf("infile:        %s\n", cpm_options->infile);
    printf("outfile:       %s\n", cpm_options->outfile);
    
    printf("fast:          %d\n", cpm_options->fast);
    printf("slow:          %d\n", cpm_options->slow);
    printf("create:        %d\n", cpm_options->create);
    printf("create_mode:   %o\n", (unsigned int)cpm_options->create_mode);
    printf("overwrite:     %d\n", cpm_options->overwrite);
    printf("append:        %d\n", cpm_options->append);
    printf("lseek:         %d\n", cpm_options->lseek);
    
    printf("lseek_options.x:    %d\n", cpm_options->lseek_options.x);
    printf("lseek_options.pos1: %ld\n", cpm_options->lseek_options.pos1);
    printf("lseek_options.pos2: %ld\n", cpm_options->lseek_options.pos2);
    printf("lseek_options.num:  %lu\n", cpm_options->lseek_options.num);
    
    printf("directory:     %d\n", cpm_options->directory);
    printf("delete_opt:    %d\n", cpm_options->delete_opt);
    printf("chmod:         %d\n", cpm_options->chmod);
    printf("chmod_mode:    %o\n", (unsigned int)cpm_options->chmod_mode);
    printf("inode:         %d\n", cpm_options->inode);
    printf("inode_number:  %lu\n", cpm_options->inode_number);
    
    printf("umask:\t%d\n", cpm_options->umask);
    for(unsigned int i=0; i<kUMASK_OPTIONS_MAX_SZ; ++i) {
        if (cpm_options->umask_options[i][0] == 0) {
            // dosli sme na koniec zoznamu nastaveni umask
            break;
        }
        printf("umask_options[%u]: %s\n", i, cpm_options->umask_options[i]);
    }
    
    printf("link:          %d\n", cpm_options->link);
    printf("truncate:      %d\n", cpm_options->truncate);
    printf("truncate_size: %ld\n", cpm_options->truncate_size);
    printf("sparse:        %d\n", cpm_options->sparse);
}
