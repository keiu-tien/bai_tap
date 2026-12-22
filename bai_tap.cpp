#include <stdio.h>
#include <stdlib.h>//cấp phát và giải phóng bộ nhớ
#include <string.h>

typedef struct {
    char dinh_dang[3];      // "P2" (ASCII) hoặc "P5" (Nhị phân)
    int chieu_rong;         // Width
    int chieu_cao;          // Height
    int gia_tri_max;        // Thường là 255
    unsigned char** du_lieu;// Mảng 2 chiều lưu pixel bằng con trỏ cấp 2
} AnhPGM;

// Giới hạn giá trị pixel trong đoạn [0, gia_tri_max] để tránh tràn số
unsigned char gioi_han(int gia_tri, int gia_tri_max) {
    if (gia_tri < 0) return 0;
    if (gia_tri > gia_tri_max) return (unsigned char)gia_tri_max;
    return (unsigned char)gia_tri;
}// khi tràn số ảnh sẽ bị lỗi

// Cấp phát động mảng 2 chiều (mảng các con trỏ hàng)
unsigned char** cap_phat_luoi(int chieu_cao, int chieu_rong) {
    unsigned char** luoi = (unsigned char**)malloc(chieu_cao * sizeof(unsigned char*));
    if (!luoi) {
        fprintf(stderr, "Loi: Khong the cap phat mang con tro hang.\n");
        return NULL;
    }

    for (int i = 0; i < chieu_cao; i++) {
        luoi[i] = (unsigned char*)malloc(chieu_rong * sizeof(unsigned char));
        if (!luoi[i]) {
            fprintf(stderr, "Loi: Khong the cap phat hang %d.\n", i);
            // Giải phóng các hàng đã cấp phát trước đó nếu xảy ra lỗi
            for (int j = 0; j < i; j++) {
                free(luoi[j]);
            }
            free(luoi);
            return NULL;
        }
    }
    return luoi;
}

// Giải phóng bộ nhớ động của mảng 2 chiều
void giai_phong_luoi(unsigned char** luoi, int chieu_cao) {
    if (!luoi) return;
    for (int i = 0; i < chieu_cao; i++) {
        free(luoi[i]);
    }
    free(luoi);
}

// Bỏ qua khoảng trắng và các dòng ghi chú (bắt đầu bằng '#') trong header PGM
void bo_qua_ghi_chu(FILE* fp) {
    int ch;
    char dong[256];
    while ((ch = fgetc(fp)) != EOF) {
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            continue;
        }
        if (ch == '#') {
            fgets(dong, sizeof(dong), fp); // Đọc bỏ phần còn lại của dòng ghi chú
        } else {
            ungetc(ch, fp); // Trả lại ký tự dữ liệu hợp lệ đầu tiên
            break;
        }
    }
}

// Đọc tệp ảnh PGM định dạng P2 hoặc P5
AnhPGM* doc_pgm(const char* ten_file) {
    FILE* fp = fopen(ten_file, "rb");
    if (!fp) {
        perror("Loi khi mo tep de doc");
        return NULL;
    }

    AnhPGM* anh = (AnhPGM*)malloc(sizeof(AnhPGM));
    if (!anh) {
        fclose(fp);
        return NULL;
    }

    // 1. Đọc định dạng (Magic Number: P2 hoặc P5)
    if (fscanf(fp, "%2s", anh->dinh_dang) != 1 ||
        (strcmp(anh->dinh_dang, "P2") != 0 && strcmp(anh->dinh_dang, "P5") != 0)) {
        fprintf(stderr, "Loi: Dinh dang PGM khong hop le hoac khong duoc ho tro.\n");
        free(anh);
        fclose(fp);
        return NULL;
    }

    // 2. Đọc chiều rộng, chiều cao và giá trị pixel tối đa
    bo_qua_ghi_chu(fp);
    if (fscanf(fp, "%d", &anh->chieu_rong) != 1) { free(anh); fclose(fp); return NULL; }

    bo_qua_ghi_chu(fp);
    if (fscanf(fp, "%d", &anh->chieu_cao) != 1) { free(anh); fclose(fp); return NULL; }

    bo_qua_ghi_chu(fp);
    if (fscanf(fp, "%d", &anh->gia_tri_max) != 1) { free(anh); fclose(fp); return NULL; }

    if (anh->chieu_rong <= 0 || anh->chieu_cao <= 0 || anh->gia_tri_max <= 0 || anh->gia_tri_max > 255) {
        fprintf(stderr, "Loi: Kich thuoc hoac gia tri max trong header khong hop le.\n");
        free(anh);
        fclose(fp);
        return NULL;
    }

    // 3. Cấp phát lưới pixel 2 chiều
    anh->du_lieu = cap_phat_luoi(anh->chieu_cao, anh->chieu_rong);
    if (!anh->du_lieu) {
        free(anh);
        fclose(fp);
        return NULL;
    }

    // 4. Đọc dữ liệu pixel
    if (strcmp(anh->dinh_dang, "P2") == 0) {
        // Định dạng ASCII (P2) — minh họa dùng số học con trỏ
        for (int i = 0; i < anh->chieu_cao; i++) {
            for (int j = 0; j < anh->chieu_rong; j++) {
                int pixel;
                if (fscanf(fp, "%d", &pixel) != 1) {
                    fprintf(stderr, "Loi: Ket thuc tep dot ngot khi doc du lieu P2.\n");
                    giai_phong_luoi(anh->du_lieu, anh->chieu_cao);
                    free(anh);
                    fclose(fp);
                    return NULL;
                }
                *(*(anh->du_lieu + i) + j) = (unsigned char)pixel;
            }
        }
    } else {
        // Định dạng Nhị phân (P5) — bỏ qua đúng 1 ký tự trắng sau gia_tri_max
        fgetc(fp);
        for (int i = 0; i < anh->chieu_cao; i++) {
            if (fread(anh->du_lieu[i], sizeof(unsigned char), anh->chieu_rong, fp) != (size_t)anh->chieu_rong) {
                fprintf(stderr, "Loi: Ket thuc tep dot ngot khi doc du lieu P5.\n");
                giai_phong_luoi(anh->du_lieu, anh->chieu_cao);
                free(anh);
                fclose(fp);
                return NULL;
            }
        }
    }

    fclose(fp);
    return anh;
}

// Ghi tệp ảnh PGM ra định dạng P2 hoặc P5
int ghi_pgm(const char* ten_file, AnhPGM* anh, const char* dinh_dang_xuat) {
    FILE* fp = fopen(ten_file, "wb");
    if (!fp) {
        perror("Loi khi mo tep de ghi");
        return 0;
    }

    fprintf(fp, "%s\n%d %d\n%d\n", dinh_dang_xuat, anh->chieu_rong, anh->chieu_cao, anh->gia_tri_max);

    if (strcmp(dinh_dang_xuat, "P2") == 0) {
        for (int i = 0; i < anh->chieu_cao; i++) {
            for (int j = 0; j < anh->chieu_rong; j++) {
                fprintf(fp, "%d ", anh->du_lieu[i][j]);
            }
            fprintf(fp, "\n");
        }
    } else {
        for (int i = 0; i < anh->chieu_cao; i++) {
            fwrite(anh->du_lieu[i], sizeof(unsigned char), anh->chieu_rong, fp);
        }
    }

    fclose(fp);
    return 1;
}

// 1. Đảo ngược màu (255 - giá trị pixel)
void dao_nguoc_mau(AnhPGM* anh) {
    for (int i = 0; i < anh->chieu_cao; i++) {
        for (int j = 0; j < anh->chieu_rong; j++) {
            anh->du_lieu[i][j] = (unsigned char)(anh->gia_tri_max - anh->du_lieu[i][j]);
        }
    }
}

// 2. Lật ảnh theo trục ngang (trái - phải)
void lat_ngang(AnhPGM* anh) {
    for (int i = 0; i < anh->chieu_cao; i++) {
        for (int j = 0; j < anh->chieu_rong / 2; j++) {
            unsigned char tam = anh->du_lieu[i][j];
            anh->du_lieu[i][j] = anh->du_lieu[i][anh->chieu_rong - 1 - j];
            anh->du_lieu[i][anh->chieu_rong - 1 - j] = tam;
        }
    }
}

// 3. Lật ảnh theo trục dọc (trên - dưới) — hoán đổi trực tiếp con trỏ hàng
void lat_doc(AnhPGM* anh) {
    for (int i = 0; i < anh->chieu_cao / 2; i++) {
        unsigned char* hang_tam = anh->du_lieu[i];
        anh->du_lieu[i] = anh->du_lieu[anh->chieu_cao - 1 - i];
        anh->du_lieu[anh->chieu_cao - 1 - i] = hang_tam;
    }
}

// 4. Xoay ảnh 90 độ theo chiều kim đồng hồ (cấp phát lại lưới mới)
void xoay_90_thuan(AnhPGM* anh) {
    int cao_moi = anh->chieu_rong;
    int rong_moi = anh->chieu_cao;
    unsigned char** luoi_moi = cap_phat_luoi(cao_moi, rong_moi);
    if (!luoi_moi) return;

    for (int i = 0; i < anh->chieu_cao; i++) {
        for (int j = 0; j < anh->chieu_rong; j++) {
            luoi_moi[j][rong_moi - 1 - i] = anh->du_lieu[i][j];
        }
    }

    giai_phong_luoi(anh->du_lieu, anh->chieu_cao);
    anh->du_lieu = luoi_moi;
    anh->chieu_cao = cao_moi;
    anh->chieu_rong = rong_moi;
}

// 5. Xoay ảnh 90 độ ngược chiều kim đồng hồ (cấp phát lại lưới mới)
void xoay_90_nguoc(AnhPGM* anh) {
    int cao_moi = anh->chieu_rong;
    int rong_moi = anh->chieu_cao;
    unsigned char** luoi_moi = cap_phat_luoi(cao_moi, rong_moi);
    if (!luoi_moi) return;

    for (int i = 0; i < anh->chieu_cao; i++) {
        for (int j = 0; j < anh->chieu_rong; j++) {
            luoi_moi[cao_moi - 1 - j][i] = anh->du_lieu[i][j];
        }
    }

    giai_phong_luoi(anh->du_lieu, anh->chieu_cao);
    anh->du_lieu = luoi_moi;
    anh->chieu_cao = cao_moi;
    anh->chieu_rong = rong_moi;
}

// 6. Điều chỉnh độ sáng và độ tương phản
void chinh_sang_tuong_phan(AnhPGM* anh, int do_sang, float tuong_phan) {
    for (int i = 0; i < anh->chieu_cao; i++) {
        for (int j = 0; j < anh->chieu_rong; j++) {
            float gia_tri = tuong_phan * (anh->du_lieu[i][j] - 128.0f) + 128.0f + do_sang;
            anh->du_lieu[i][j] = gioi_han((int)(gia_tri + 0.5f), anh->gia_tri_max);
        }
    }
}

int main() {
    char file_vao[100], file_ra[100], dinh_dang_ra[3];
    int lua_chon;

    printf("Nhap ten tep anh PGM dau vao: ");
    scanf("%99s", file_vao);

    AnhPGM* anh = doc_pgm(file_vao);
    if (!anh) return 1;

    printf("Da tai anh %s (%dx%d, gia tri max = %d)\n",
           anh->dinh_dang, anh->chieu_rong, anh->chieu_cao, anh->gia_tri_max);

    do {
        printf("\n--- TRINH XU LY ANH PGM ---\n");
        printf("1. Dao nguoc mau\n");
        printf("2. Lat ngang (trai - phai)\n");
        printf("3. Lat doc (tren - duoi)\n");
        printf("4. Xoay 90 do theo chieu kim dong ho\n");
        printf("5. Xoay 90 do nguoc chieu kim dong ho\n");
        printf("6. Dieu chinh do sang & do tuong phan\n");
        printf("7. Luu anh & Thoat\n");
        printf("0. Thoat khong luu\n");
        printf("Lua chon cua ban: ");
        scanf("%d", &lua_chon);

        switch (lua_chon) {
            case 1:
                dao_nguoc_mau(anh);
                printf("Da dao nguoc mau.\n");
                break;
            case 2:
                lat_ngang(anh);
                printf("Da lat anh theo truc ngang.\n");
                break;
            case 3:
                lat_doc(anh);
                printf("Da lat anh theo truc doc.\n");
                break;
            case 4:
                xoay_90_thuan(anh);
                printf("Da xoay 90 do thuan chieu (%dx%d).\n", anh->chieu_rong, anh->chieu_cao);
                break;
            case 5:
                xoay_90_nguoc(anh);
                printf("Da xoay 90 do nguoc chieu (%dx%d).\n", anh->chieu_rong, anh->chieu_cao);
                break;
            case 6: {
                int do_sang;
                float tuong_phan;
                printf("Nhap muc do sang (vi du: -50 den 50): ");
                scanf("%d", &do_sang);
                printf("Nhap he so tuong phan (vi du: 0.5 den 2.0, 1.0 = giu nguyen): ");
                scanf("%f", &tuong_phan);
                chinh_sang_tuong_phan(anh, do_sang, tuong_phan);
                printf("Da dieu chinh do sang va do tuong phan.\n");
                break;
            }
            case 7:
                printf("Nhap ten tep dau ra: ");
                scanf("%99s", file_ra);
                printf("Dinh dang dau ra (P2 hoac P5): ");
                scanf("%2s", dinh_dang_ra);
                if (ghi_pgm(file_ra, anh, dinh_dang_ra)) {
                    printf("Da luu thanh cong vao %s.\n", file_ra);
                }
                lua_chon = 0; // Thoát sau khi lưu
                break;
            case 0:
                break;
            default:
                printf("Lua chon khong hop le.\n");
        }
    } while (lua_chon != 0);

    // Giải phóng toàn bộ bộ nhớ đã cấp phát
    giai_phong_luoi(anh->du_lieu, anh->chieu_cao);
    free(anh);

    return 0;
}