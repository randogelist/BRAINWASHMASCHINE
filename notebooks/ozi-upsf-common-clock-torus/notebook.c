#include "qft_torus_clock.h"
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NOTEBOOK_SIZE 1080u

static int write_u16(FILE *file,uint16_t value) {
    unsigned char bytes[2]={(unsigned char)value,(unsigned char)(value>>8)};
    return fwrite(bytes,1,sizeof bytes,file)==sizeof bytes;
}

static int write_u32(FILE *file,uint32_t value) {
    unsigned char bytes[4]={
        (unsigned char)value,(unsigned char)(value>>8),
        (unsigned char)(value>>16),(unsigned char)(value>>24)
    };
    return fwrite(bytes,1,sizeof bytes,file)==sizeof bytes;
}

static unsigned char to_byte(double value) {
    if (value<=0.0) return 0u;
    if (value>=1.0) return 255u;
    return (unsigned char)(255.0*value+0.5);
}

static void palette(double value,unsigned char bgr[3]) {
    static const double anchors[6][3]={
        {0.002,0.004,0.025},
        {0.030,0.090,0.300},
        {0.020,0.650,0.900},
        {0.500,0.090,0.820},
        {0.980,0.300,0.035},
        {1.000,0.970,0.480}
    };
    if (value<0.0) value=0.0;
    if (value>1.0) value=1.0;
    double scaled=value*5.0;
    unsigned segment=(unsigned)scaled;
    if (segment>4u) segment=4u;
    double t=scaled-(double)segment;
    double red=anchors[segment][0]+t*(anchors[segment+1u][0]-anchors[segment][0]);
    double green=anchors[segment][1]+t*(anchors[segment+1u][1]-anchors[segment][1]);
    double blue=anchors[segment][2]+t*(anchors[segment+1u][2]-anchors[segment][2]);
    bgr[0]=to_byte(blue);
    bgr[1]=to_byte(green);
    bgr[2]=to_byte(red);
}

static int write_bmp_header(FILE *file,unsigned size) {
    uint32_t row_bytes=3u*size;
    uint32_t image_bytes=row_bytes*size;
    uint32_t file_bytes=54u+image_bytes;
    return fwrite("BM",1,2,file)==2 &&
           write_u32(file,file_bytes) && write_u16(file,0u) && write_u16(file,0u) &&
           write_u32(file,54u) && write_u32(file,40u) && write_u32(file,size) &&
           write_u32(file,size) && write_u16(file,1u) && write_u16(file,24u) &&
           write_u32(file,0u) && write_u32(file,image_bytes) && write_u32(file,2835u) &&
           write_u32(file,2835u) && write_u32(file,0u) && write_u32(file,0u);
}

int main(int argc,char **argv) {
    const char *bmp_path=argc>1?argv[1]:"output/ozi_upfs_common_clock_1080.bmp";
    const char *table_path=argc>2?argv[2]:"output/ozi_upfs_common_clock_1080.tsv";
    if (argc>3) {
        fprintf(stderr,"Usage: %s [OUTPUT.bmp [ROWS.tsv]]\n",argv[0]);
        return 2;
    }

    FILE *bmp=fopen(bmp_path,"wb");
    if (!bmp) {
        fprintf(stderr,"Could not open %s: %s\n",bmp_path,strerror(errno));
        return 1;
    }
    if (!write_bmp_header(bmp,NOTEBOOK_SIZE)) {
        fprintf(stderr,"Could not write BMP header\n");
        fclose(bmp);
        return 1;
    }

    double *row_time=calloc(NOTEBOOK_SIZE,sizeof *row_time);
    double *row_min=calloc(NOTEBOOK_SIZE,sizeof *row_min);
    double *row_mean=calloc(NOTEBOOK_SIZE,sizeof *row_mean);
    double *row_max=calloc(NOTEBOOK_SIZE,sizeof *row_max);
    unsigned char *pixels=malloc(3u*NOTEBOOK_SIZE);
    if (!row_time || !row_min || !row_mean || !row_max || !pixels) {
        fputs("Allocation failure\n",stderr);
        fclose(bmp);
        free(row_time); free(row_min); free(row_mean); free(row_max); free(pixels);
        return 1;
    }

    double maximum_mass_error=0.0;
    for (unsigned file_row=0;file_row<NOTEBOOK_SIZE;++file_row) {
        unsigned y=NOTEBOOK_SIZE-1u-file_row;
        double b=qft_torus_clock_row_time(y,NOTEBOOK_SIZE);
        double minimum=INFINITY,maximum=-INFINITY,sum=0.0;
        for (unsigned x=0;x<NOTEBOOK_SIZE;++x) {
            unsigned sample=(x+NOTEBOOK_SIZE/2u)%NOTEBOOK_SIZE;
            double density=qft_torus_clock_density(NOTEBOOK_SIZE,sample,b);
            if (density<minimum) minimum=density;
            if (density>maximum) maximum=density;
            sum+=density;
            double display=qft_torus_clock_display(density,NOTEBOOK_SIZE);
            palette(display,pixels+3u*x);
        }
        row_time[y]=b;
        row_min[y]=minimum;
        row_mean[y]=sum/(double)NOTEBOOK_SIZE;
        row_max[y]=maximum;
        double mass_error=fabs(row_mean[y]-1.0);
        if (mass_error>maximum_mass_error) maximum_mass_error=mass_error;
        if (fwrite(pixels,3u,NOTEBOOK_SIZE,bmp)!=NOTEBOOK_SIZE) {
            fprintf(stderr,"Could not write BMP row %u\n",y);
            fclose(bmp);
            free(row_time); free(row_min); free(row_mean); free(row_max); free(pixels);
            return 1;
        }
    }
    if (fclose(bmp)!=0) {
        fprintf(stderr,"Could not close %s\n",bmp_path);
        free(row_time); free(row_min); free(row_mean); free(row_max); free(pixels);
        return 1;
    }

    FILE *table=fopen(table_path,"wb");
    if (!table) {
        fprintf(stderr,"Could not open %s: %s\n",table_path,strerror(errno));
        free(row_time); free(row_min); free(row_mean); free(row_max); free(pixels);
        return 1;
    }
    fputs("row\tb\tminimum\tmean\tmaximum\n",table);
    for (unsigned y=0;y<NOTEBOOK_SIZE;++y)
        fprintf(table,"%u\t%.17g\t%.17g\t%.17g\t%.17g\n",
                y,row_time[y],row_min[y],row_mean[y],row_max[y]);
    if (fclose(table)!=0) {
        fprintf(stderr,"Could not close %s\n",table_path);
        free(row_time); free(row_min); free(row_mean); free(row_max); free(pixels);
        return 1;
    }

    printf("COMPLETE OZI_UPSF_COMMON_CLOCK_NOTEBOOK\n");
    printf("BMP=%s\nROWS=%s\nSIZE=%ux%u\n",bmp_path,table_path,NOTEBOOK_SIZE,NOTEBOOK_SIZE);
    printf("B_MAX=%.17g\nINITIAL_PEAK=%.17g\nFINAL_RANGE=[%.17g,%.17g]\nMAX_MASS_ERROR=%.3e\n",
           row_time[NOTEBOOK_SIZE-1u],row_max[0],
           row_min[NOTEBOOK_SIZE-1u],row_max[NOTEBOOK_SIZE-1u],maximum_mass_error);

    free(row_time); free(row_min); free(row_mean); free(row_max); free(pixels);
    return 0;
}
