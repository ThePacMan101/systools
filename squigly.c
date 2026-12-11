#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>

#define WID 40
#define HEI 35
typedef uint8_t color_t;
typedef uint8_t brightness_t;
typedef brightness_t grayscalespace_t[HEI][WID];
typedef color_t colorspace_t[HEI][WID];

#define RAMP(X) \
    X( 0,'$') X( 1,'@') X( 2,'B') X( 3,'%') X( 4,'8') X( 5,'&') X( 6,'W') X( 7,'M') X( 8,'#') X( 9,'*') \
    X(10,'o') X(11,'a') X(12,'h') X(13,'k') X(14,'b') X(15,'d') X(16,'p') X(17,'q') X(18,'w') X(19,'m') \
    X(20,'Z') X(21,'O') X(22,'0') X(23,'Q') X(24,'L') X(25,'C') X(26,'J') X(27,'U') X(28,'Y') X(29,'X') \
    X(30,'z') X(31,'c') X(32,'v') X(33,'u') X(34,'n') X(35,'x') X(36,'r') X(37,'j') X(38,'f') X(39,'t') \
    X(40,'/') X(41,'\\')X(42,'|') X(43,'(') X(44,')') X(45,'1') X(46,'{') X(47,'}') X(48,'[') X(49,']') \
    X(50,'?') X(51,'-') X(52,'_') X(53,'+') X(54,'~') X(55,'<') X(56,'>') X(57,'i') X(58,'!') X(59,'l') \
    X(60,'I') X(61,';') X(62,':') X(63,',') X(64,'"') X(65,'^') X(66,'`') X(67,'\'')X(68,'.') X(69,' ')

#define AS_CHAR(i, c)  c,
#define AS_INDEX(i, c) [(unsigned char)(c)] = (i),

static const char          ramp[70 + 1] = { RAMP(AS_CHAR) '\0' };
static const unsigned char unramp[256]  = { RAMP(AS_INDEX) };

#undef AS_CHAR
#undef AS_INDEX
#undef RAMP

// static const char ramp[70+1] = "$@B%8&WM#*oahkbdpqwmZO0QLCJUYXzcvunx"
//                                "rjft/\\|()1{}[]?-_+~<>i!lI;:,\"^`'. ";
//


char get_char_from_brightness(brightness_t br){
    size_t idx = (br * 69 + 127) / 255;
    return ramp[idx];
}

void set_color_ansi(char buff[32] , color_t r, color_t g, color_t b){
#define PAINT_FG "\033[38;2;"
    snprintf(buff,32, PAINT_FG "%d;%d;%dm",r,g,b);
#undef PAINT_FG
}

void print_brightness(brightness_t br){
    char c = get_char_from_brightness(br);
    switch(c){
        case '(':
            printf("%c)",c);
            break;
        case '{':
            printf("%c}",c);
            break;
        case '[':
            printf("%c]",c);
            break;
        default:
            printf("%c%c",c,c);
    }
}

void print_color(color_t r,color_t g,color_t b){
    char color[32];
    set_color_ansi(color,r,g,b);
    printf("%s",color);
}

void print_pixel(brightness_t br, color_t r, color_t g, color_t b){
    print_color(r,g,b);
    print_brightness(br);
}

void canvas_init(grayscalespace_t gr,colorspace_t r,colorspace_t g,colorspace_t b){
    for(int y = 0 ; y < HEI ; ++y)
        for(int x = 0 ; x < WID ; ++x){
            gr[y][x] = 0x00;
            r[y][x] = 0x00;
            g[y][x] = 0x00;
            b[y][x] = 0x00;
        }
}

void canvas_draw(grayscalespace_t gr,colorspace_t r,colorspace_t g,colorspace_t b){
    for(int y = 0 ; y < HEI-1 ; ++y){
        for(int x = 0 ; x < WID ; ++x){
            print_pixel(gr[y][x] , r[y][x] , g[y][x] , b[y][x]);
        }
        printf("\n");
    }
}
float lerp(float a, float b, float f){
    return a * (1.0 - f) + (b * f);
}

#define ITERATE(CODE)               \
{                                   \
    for(int y=0 ; y < HEI ; ++y){     \
        for(int x=0 ; x < WID ; ++x){ \
            CODE                    \
        }                           \
    }                               \
}

char flower[] =
"              .@.                                    .                     \n"
"              @m@,.                                 .@                     \n"
"             .@m%nm@,.                            .@m@                     \n"
"            .@nvv%vnmm@,.                      .@mn%n@                     \n"
"           .@mnvvv%vvnnmm@,.                .@mmnv%vn@,                    \n"
"           @mmnnvvv%vvvvvnnmm@,.        .@mmnnvvv%vvnm@                    \n"
"           @mmnnvvvvv%vvvvvvnnmm@, ;;;@mmnnvvvvv%vvvnm@,                   \n"
"           `@mmnnvvvvvv%vvvvvnnmmm;;@mmnnvvvvvv%vvvvnmm@                   \n"
"            `@mmmnnvvvvvv%vvvnnmmm;%mmnnvvvvvv%vvvvnnmm@                   \n"
"              `@m%v%v%v%v%v;%;%;%;%;%;%;%%%vv%vvvvnnnmm@                   \n"
"              .,mm@@@@@mm%;;@@m@m@@m@@m@mm;;%%vvvnnnmm@;@,.                \n"
"           .,@mmmmmmvv%%;;@@vmvvvvvvvvvmvm@@;;%%vvnnm@;%mmm@,              \n"
"        .,@mmnnvvvvv%%;;@@vvvvv%%%%%%%vvvvmm@@;;%%mm@;%%nnnnm@,            \n"
"     .,@mnnvv%v%v%v%%;;@mmvvvv%%;*;*;%%vvvvmmm@;;%m;%%v%v%v%vmm@,.         \n"
" ,@mnnvv%v%v%v%v%v%v%;;@@vvvv%%;*;*;*;%%vvvvm@@;;m%%%v%v%v%v%v%vnnm@,      \n"
" `    `@mnnvv%v%v%v%%;;@mvvvvv%%;;*;;%%vvvmmmm@;;%m;%%v%v%v%vmm@'   '      \n"
"         `@mmnnvvvvv%%;;@@mvvvv%%%%%%%vvvvmm@@;;%%mm@;%%nnnnm@'            \n"
"            `@mmmmmmvv%%;;@@mvvvvvvvvvvmmm@@;;%%mmnmm@;%mmm@'              \n"
"               `mm@@@@@mm%;;@m@@m@m@m@@m@@;;%%vvvvvnmm@;@'                 \n"
"              ,@m%v%v%v%v%v;%;%;%;%;%;%;%;%vv%vvvvvnnmm@                   \n"
"            .@mmnnvvvvvvv%vvvvnnmm%mmnnvvvvvvv%vvvvnnmm@                   \n"
"           .@mmnnvvvvvv%vvvvvvnnmm'`@mmnnvvvvvv%vvvnnmm@                   \n"
"           @mmnnvvvvv%vvvvvvnnmm@':%::`@mmnnvvvv%vvvnm@'                   \n"
"           @mmnnvvv%vvvvvnnmm@'`:::%%:::'`@mmnnvv%vvmm@                    \n"
"           `@mnvvv%vvnnmm@'     `:;%%;:'     `@mvv%vm@'                    \n"
"            `@mnv%vnnm@'          `;%;'         `@n%n@                     \n"
"             `@m%mm@'              ;%;.           `@m@                     \n"
"              @m@'                 `;%;             `@                     \n"
"              `@'                   ;%;.             '                     \n"
"               `                    `;%;                                   \n"
;

char rain[] =
" /    /// / / / / // / /    /  /  /  / / // /  /  //      / /   //   /  /  \n"
"  /    //   / //  / // /   / / / / // /   /  /  /  / /  / /   / //    /   /\n"
"//     ///   // //   // / // //////  / //  / / / / / / ///  // /  // / / / \n"
" // / // /   ///  //    / //  / /  / / / /   // / // ///  ////  ///  / / / \n"
" / / / / /  / / /    //   /  /   /  / /   /   /    // //  ///  ///   / / / \n"
"//  / / / / /  /      /  /    / // ///   / / / / / / / //// / / / /  / / / \n"
" /  /   /       /      /    /      //        /      /// ///    / /     /// \n"
" /  ////  /     ///  /   /    /    /  /    /    /   /   / //   /       /   \n"
" / // //    /      /          /        /        ///   /    /   /     /     \n"
"   ////                       /          ///     /              /          \n"
"    /  /      /         /         /    /      /      /      /     /     /  \n"
" //      /                  /          /           /      /        /  /    \n"
"/   //     /     /              /     /        / /                  /      \n"
"                         /               /           /       /             \n"
"       /          /        /                                     //        \n"
"                                   //         /                            \n"
"  /   /                                                                    \n"
"                      // /                            /                    \n"
"           /                                                   /     /     \n"
"   /               / /                   ///        /  /                   \n"
" /   /                            /           /              //            \n"
" /          /    /    /      /           / /        //       /   /  /   /  \n"
" //  /     /         /    /    /   //          / /       / /          /   /\n"
"///      /     /     /      //    ///       ////    /      /        / // / \n"
" //  /  / / / ///    /      /     /     /     /     /         //    /      \n"
" //  //   /     /    / / / / /    /       /    /  /     // /   /  /    /   \n"
"//   /         /         /   / //   / //  // // / / /  / // /   / /   / /  \n"
" / / /// // / /     /     /  ///    //  /     /  /     /    /   /   / // / \n"
" /// / //// // / /  / / /  / / /// // / /    ///  //// / //// // / / / / / \n"
" //// // //   / / / / //// /   // / //  ////  /// / //  /// // / // // / //\n"
;


void ascii_art_to_grayscale(char* art, grayscalespace_t gr){
    for (int y = 0; y < HEI; ++y)
        for (int x = 0; x < WID; ++x)
            gr[y][x] = 0xFF;

    int x = 0, y = 0;
    for (const char *p = art; *p != '\0' && y < HEI; ++p) {
        if (*p == '\n') { ++y; x = 0; continue; }

        if (x % 2 == 0 && x / 2 < WID) {
            unsigned idx = unramp[(unsigned char)*p];
            gr[y][x / 2] = (idx * 255 + 34) / 69;
        }
        ++x;
    }
}

void ascii_art_to_grayscale_tiled(const char *art, grayscalespace_t gr){
    int aw = 0;
    while (art[aw] != '\n' && art[aw] != '\0') ++aw;
    int ah = 0;
    for (const char *p = art; *p; ++p) if (*p == '\n') ++ah;

    ITERATE(
        char c = art[(y % ah) * (aw + 1) + (x * 2) % aw];
        gr[y][x] = (unramp[(unsigned char)c] * 255 + 34) / 69;
    )
}

void grayscalespace_copy(grayscalespace_t dest, grayscalespace_t orig){
    ITERATE(
        dest[y][x] = orig[y][x];
    )
}

void grayscalespace_paste_over(grayscalespace_t dest, grayscalespace_t orig){
    ITERATE(
        if(orig[y][x] != 0xFF){
            dest[y][x] = orig[y][x];
        }
    )
}

static inline int wrap(int v, int n){
    return ((v % n) + n) % n;
}

void grayscalespace_move_wrap(grayscalespace_t gr, int dx,int dy){
    grayscalespace_t buff;
    ITERATE(
        int new_y = wrap(y-dy,HEI);
        int new_x = wrap(x-dx,WID);
        buff[new_y][new_x] = gr[y][x];
    )
    grayscalespace_copy(gr,buff);
}

int main(void){
    grayscalespace_t gr;
    colorspace_t     r;
    colorspace_t     g;
    colorspace_t     b;
    canvas_init(gr,r,g,b);

    grayscalespace_t flower_gr;
    ascii_art_to_grayscale(flower,flower_gr);

    grayscalespace_t rain_gr;
    ascii_art_to_grayscale_tiled(rain,rain_gr);

    ITERATE(
        r[y][x] = lerp(0,255,(float)x/WID);
    )

    float time = 1;
    float dt = 16;
    while(1){
        time += dt;
        if(time >= 255 || time <= 0){
            dt*=-1;
            time += dt;
        }

        grayscalespace_copy(gr,flower_gr);
        grayscalespace_move_wrap(rain_gr,1,-1);
        grayscalespace_paste_over(gr,rain_gr);

        printf("\033[2J"); // ERASE

        ITERATE(
            r[y][x] = lerp(128,255,time/255);
            // g[y][x] = lerp(,127,time/255);
            b[y][x] = lerp(0,240,-(255-time)/255);
            g[y][x] = 0x20;//lerp(200,255,-(255-time)/255);
        )

        ITERATE(
            if(rain_gr[y][x] != 0xFF){
                r[y][x] = 0x77;
                g[y][x] = lerp(100,255,(x+time)/(WID+255));
                b[y][x] = lerp(240,255,time/255);
            }
        )

        canvas_draw(gr,r,g,b);

        int ms = 64;
        usleep(ms * 1000);
  }

  return 0;
}
