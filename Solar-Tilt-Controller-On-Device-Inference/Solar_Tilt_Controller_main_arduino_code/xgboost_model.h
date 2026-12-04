// Microcontroller Auto-Generated Model - XGBoost
// Target Board: ESP32-S3-WROOM-1 N16R8
// Number of input features: 5
// Number of output classes: 7

#ifndef XGBOOST_MODEL_H
#define XGBOOST_MODEL_H

#include <string.h>
#include <math.h>
static inline void softmax(double *x, int size, double *result) {
    double max = x[0];
    for (int i = 1; i < size; ++i) {
        if (x[i] > max)
            max = x[i];
    }
    double sum = 0.0;
    for (int i = 0; i < size; ++i) {
        result[i] = exp(x[i] - max);
        sum += result[i];
    }
    for (int i = 0; i < size; ++i)
        result[i] /= sum;
}
void predict_xgb(const double * input, double * output) {
    double var0[7];
    double var1;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            var1 = 0.33878547;
        } else {
            var1 = -0.056087982;
        }
    } else {
        var1 = -0.058238547;
    }
    double var2;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            var2 = 0.24434511;
        } else {
            var2 = -0.055359285;
        }
    } else {
        var2 = -0.05759559;
    }
    double var3;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var3 = 0.1971386;
            } else {
                var3 = 0.10451075;
            }
        } else {
            if (input[2] < 0.051) {
                var3 = 0.011717022;
            } else {
                var3 = -0.054629076;
            }
        }
    } else {
        var3 = -0.057005405;
    }
    double var4;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            var4 = 0.1616291;
        } else {
            var4 = -0.054032993;
        }
    } else {
        var4 = -0.056453962;
    }
    double var5;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            if (input[0] < 198.0) {
                var5 = 0.14118354;
            } else {
                if (input[1] < 30.14) {
                    var5 = 0.028004453;
                } else {
                    var5 = 0.09417825;
                }
            }
        } else {
            var5 = -0.05339948;
        }
    } else {
        var5 = -0.055936962;
    }
    double var6;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var6 = 0.12541291;
            } else {
                if (input[1] < 30.14) {
                    var6 = 0.025657846;
                } else {
                    var6 = 0.08625706;
                }
            }
        } else {
            if (input[2] < 0.051) {
                var6 = 0.004566894;
            } else {
                var6 = -0.05271988;
            }
        }
    } else {
        var6 = -0.05545211;
    }
    double var7;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            var7 = 0.11111156;
        } else {
            var7 = -0.05219487;
        }
    } else {
        var7 = -0.05499751;
    }
    double var8;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var8 = 0.10324527;
            } else {
                if (input[1] < 30.14) {
                    var8 = 0.018315976;
                } else {
                    var8 = 0.07207107;
                }
            }
        } else {
            if (input[2] < 0.051) {
                var8 = 0.0012861307;
            } else {
                var8 = -0.051529247;
            }
        }
    } else {
        var8 = -0.054572076;
    }
    double var9;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var9 = 0.0954267;
            } else {
                if (input[1] < 30.14) {
                    var9 = 0.016612185;
                } else {
                    var9 = 0.067155294;
                }
            }
        } else {
            if (input[2] < 0.051) {
                var9 = 0.000597569;
            } else {
                var9 = -0.050951328;
            }
        }
    } else {
        var9 = -0.05417452;
    }
    double var10;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var10 = 0.08906349;
            } else {
                if (input[1] < 30.14) {
                    var10 = 0.015028395;
                } else {
                    var10 = 0.06281472;
                }
            }
        } else {
            if (input[1] < 30.21) {
                var10 = -0.0029379034;
            } else {
                var10 = -0.05132363;
            }
        }
    } else {
        var10 = -0.053803492;
    }
    double var11;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            if (input[0] < 198.0) {
                if (input[2] < 0.0487) {
                    var11 = 0.08380117;
                } else {
                    var11 = 0.033797793;
                }
            } else {
                if (input[1] < 30.14) {
                    var11 = 0.01355528;
                } else {
                    var11 = 0.058949936;
                }
            }
        } else {
            var11 = -0.04994652;
        }
    } else {
        var11 = -0.053457838;
    }
    double var12;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var12 = 0.07942142;
            } else {
                if (input[1] < 30.14) {
                    var12 = 0.012184626;
                } else {
                    var12 = 0.055482306;
                }
            }
        } else {
            if (input[1] < 30.21) {
                var12 = -0.0013107861;
            } else {
                var12 = -0.050471183;
            }
        }
    } else {
        var12 = -0.05313613;
    }
    double var13;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var13 = 0.07570281;
            } else {
                if (input[1] < 30.14) {
                    var13 = 0.0109091755;
                } else {
                    var13 = 0.05234903;
                }
            }
        } else {
            if (input[1] < 30.21) {
                var13 = -0.0008626582;
            } else {
                var13 = -0.0499937;
            }
        }
    } else {
        var13 = -0.052836794;
    }
    double var14;
    if (input[0] < 201.0) {
        if (input[2] < 0.0503) {
            if (input[0] < 198.0) {
                if (input[2] < 0.0487) {
                    var14 = 0.07251702;
                } else {
                    var14 = 0.02728546;
                }
            } else {
                if (input[1] < 30.14) {
                    var14 = 0.009722427;
                } else {
                    var14 = 0.049499586;
                }
            }
        } else {
            var14 = -0.048321676;
        }
    } else {
        var14 = -0.05255857;
    }
    double var15;
    if (input[0] < 201.0) {
        if (input[2] < 0.0494) {
            if (input[0] < 198.0) {
                var15 = 0.06981474;
            } else {
                if (input[1] < 30.14) {
                    var15 = 0.008618587;
                } else {
                    var15 = 0.04689297;
                }
            }
        } else {
            if (input[1] < 30.21) {
                var15 = 0.0007121459;
            } else {
                var15 = -0.049212445;
            }
        }
    } else {
        var15 = -0.052299727;
    }
    double var16;
    if (input[0] < 350.0) {
        if (input[0] < 201.0) {
            if (input[0] < 198.0) {
                var16 = -0.057679098;
            } else {
                if (input[1] < 30.39) {
                    var16 = 0.057798166;
                } else {
                    var16 = 0.005785123;
                }
            }
        } else {
            if (input[2] < 0.0494) {
                var16 = 0.34454688;
            } else {
                var16 = -0.056316163;
            }
        }
    } else {
        var16 = -0.058222085;
    }
    double var17;
    if (input[0] < 350.0) {
        if (input[0] < 201.0) {
            if (input[0] < 198.0) {
                var17 = -0.057020277;
            } else {
                if (input[1] < 30.14) {
                    var17 = 0.07026923;
                } else {
                    var17 = 0.00020904001;
                }
            }
        } else {
            if (input[2] < 0.0494) {
                var17 = 0.24755214;
            } else {
                var17 = -0.055595905;
            }
        }
    } else {
        var17 = -0.057578743;
    }
    double var18;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var18 = -0.056410026;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var18 = 0.037775774;
                } else {
                    var18 = 0.19581729;
                }
            } else {
                var18 = -0.054921765;
            }
        }
    } else {
        var18 = -0.056988098;
    }
    double var19;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var19 = -0.055830527;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var19 = 0.035237763;
                } else {
                    var19 = 0.16331677;
                }
            } else {
                var19 = -0.05427708;
            }
        }
    } else {
        var19 = -0.056436002;
    }
    double var20;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var20 = -0.05528474;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var20 = 0.034343723;
                } else {
                    var20 = 0.1409731;
                }
            } else {
                var20 = -0.053655356;
            }
        }
    } else {
        var20 = -0.055918247;
    }
    double var21;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var21 = -0.054763056;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var21 = 0.03207172;
                } else {
                    var21 = 0.124696426;
                }
            } else {
                var21 = -0.053053048;
            }
        }
    } else {
        var21 = -0.05543254;
    }
    double var22;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var22 = -0.054267593;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var22 = 0.030049613;
                } else {
                    var22 = 0.11234913;
                }
            } else {
                var22 = -0.052467562;
            }
        }
    } else {
        var22 = -0.054976918;
    }
    double var23;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var23 = -0.053798653;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var23 = 0.02950253;
                } else {
                    var23 = 0.10269771;
                }
            } else {
                var23 = -0.05189663;
            }
        }
    } else {
        var23 = -0.054550298;
    }
    double var24;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var24 = -0.05335013;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var24 = 0.027814213;
                } else {
                    var24 = 0.0949778;
                }
            } else {
                var24 = -0.051338;
            }
        }
    } else {
        var24 = -0.054151386;
    }
    double var25;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var25 = -0.052922722;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var25 = 0.026292358;
                } else {
                    var25 = 0.08868902;
                }
            } else {
                var25 = -0.050789364;
            }
        }
    } else {
        var25 = -0.053778794;
    }
    double var26;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var26 = -0.052515;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var26 = 0.024915248;
                } else {
                    var26 = 0.08348952;
                }
            } else {
                var26 = -0.050248276;
            }
        }
    } else {
        var26 = -0.05343137;
    }
    double var27;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var27 = -0.052124586;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var27 = 0.023664178;
                } else {
                    var27 = 0.079137556;
                }
            } else {
                var27 = -0.049712237;
            }
        }
    } else {
        var27 = -0.05310768;
    }
    double var28;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var28 = -0.051749792;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var28 = 0.022523027;
                } else {
                    var28 = 0.07545714;
                }
            } else {
                var28 = -0.04917863;
            }
        }
    } else {
        var28 = -0.052806098;
    }
    double var29;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var29 = -0.05138846;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var29 = 0.021477828;
                } else {
                    var29 = 0.07231703;
                }
            } else {
                var29 = -0.048644792;
            }
        }
    } else {
        var29 = -0.0525254;
    }
    double var30;
    if (input[0] < 350.0) {
        if (input[0] < 198.0) {
            var30 = -0.05103795;
        } else {
            if (input[2] < 0.0494) {
                if (input[0] < 201.0) {
                    var30 = 0.020516513;
                } else {
                    var30 = 0.06961727;
                }
            } else {
                var30 = -0.04810802;
            }
        }
    } else {
        var30 = -0.052263774;
    }
    double var31;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var31 = -0.0580145;
        } else {
            if (input[2] < 0.0503) {
                var31 = 0.3384285;
            } else {
                var31 = -0.056108948;
            }
        }
    } else {
        var31 = -0.058204442;
    }
    double var32;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var32 = -0.057363223;
        } else {
            if (input[2] < 0.0503) {
                var32 = 0.24456663;
            } else {
                var32 = -0.055382013;
            }
        }
    } else {
        var32 = -0.057560127;
    }
    double var33;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var33 = -0.056763303;
        } else {
            if (input[2] < 0.0503) {
                var33 = 0.1938604;
            } else {
                var33 = -0.05470034;
            }
        }
    } else {
        var33 = -0.05696855;
    }
    double var34;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var34 = -0.056201644;
        } else {
            if (input[2] < 0.0503) {
                var34 = 0.16180055;
            } else {
                var34 = -0.054047074;
            }
        }
    } else {
        var34 = -0.056415375;
    }
    double var35;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var35 = -0.0556719;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 496.0) {
                    var35 = 0.1417339;
                } else {
                    var35 = 0.077846974;
                }
            } else {
                var35 = -0.053415652;
            }
        }
    } else {
        var35 = -0.05589647;
    }
    double var36;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var36 = -0.055173077;
        } else {
            if (input[2] < 0.0503) {
                var36 = 0.12356128;
            } else {
                var36 = -0.052802455;
            }
        }
    } else {
        var36 = -0.05540933;
    }
    double var37;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var37 = -0.054702867;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 496.0) {
                    var37 = 0.11291926;
                } else {
                    var37 = 0.06196032;
                }
            } else {
                var37 = -0.05220486;
            }
        }
    } else {
        var37 = -0.05495233;
    }
    double var38;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var38 = -0.054258913;
        } else {
            if (input[2] < 0.0503) {
                if (input[1] < 29.61) {
                    var38 = 0.059139173;
                } else {
                    var38 = 0.103266455;
                }
            } else {
                var38 = -0.05162045;
            }
        }
    } else {
        var38 = -0.054524064;
    }
    double var39;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var39 = -0.053841453;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 496.0) {
                    var39 = 0.09538516;
                } else {
                    var39 = 0.05162685;
                }
            } else {
                var39 = -0.05104704;
            }
        }
    } else {
        var39 = -0.0541234;
    }
    double var40;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var40 = -0.05344831;
        } else {
            if (input[2] < 0.0503) {
                if (input[1] < 29.61) {
                    var40 = 0.0490676;
                } else {
                    var40 = 0.08914816;
                }
            } else {
                var40 = -0.050482262;
            }
        }
    } else {
        var40 = -0.053748813;
    }
    double var41;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var41 = -0.053078126;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 496.0) {
                    var41 = 0.08378073;
                } else {
                    var41 = 0.043572325;
                }
            } else {
                var41 = -0.04992367;
            }
        }
    } else {
        var41 = -0.053399242;
    }
    double var42;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var42 = -0.052729048;
        } else {
            if (input[2] < 0.0503) {
                if (input[1] < 29.61) {
                    var42 = 0.041289195;
                } else {
                    var42 = 0.079538964;
                }
            } else {
                var42 = -0.049368706;
            }
        }
    } else {
        var42 = -0.053073343;
    }
    double var43;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var43 = -0.052399557;
        } else {
            if (input[2] < 0.0503) {
                if (input[1] < 29.61) {
                    var43 = 0.038199943;
                } else {
                    var43 = 0.07579915;
                }
            } else {
                var43 = -0.04881476;
            }
        }
    } else {
        var43 = -0.05276912;
    }
    double var44;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var44 = -0.052087862;
        } else {
            if (input[2] < 0.0503) {
                if (input[1] < 29.61) {
                    var44 = 0.035628214;
                } else {
                    var44 = 0.072626196;
                }
            } else {
                var44 = -0.048259158;
            }
        }
    } else {
        var44 = -0.05248567;
    }
    double var45;
    if (input[0] < 502.0) {
        if (input[0] < 350.0) {
            var45 = -0.051791895;
        } else {
            if (input[2] < 0.0503) {
                if (input[1] < 29.61) {
                    var45 = 0.032938138;
                } else {
                    var45 = 0.06988098;
                }
            } else {
                var45 = -0.04769921;
            }
        }
    } else {
        var45 = -0.05222082;
    }
    double var46;
    if (input[0] < 652.3) {
        if (input[0] < 502.0) {
            if (input[1] < 29.61) {
                if (input[0] < 485.0) {
                    var46 = -0.03211009;
                } else {
                    var46 = 0.057798166;
                }
            } else {
                var46 = -0.058102097;
            }
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 648.0) {
                    var46 = 0.34159726;
                } else {
                    var46 = 0.110526316;
                }
            } else {
                var46 = -0.05616957;
            }
        }
    } else {
        var46 = -0.058181524;
    }
    double var47;
    if (input[0] < 652.3) {
        if (input[0] < 502.0) {
            if (input[1] < 29.61) {
                if (input[4] < 14.403) {
                    var47 = -0.034167606;
                } else {
                    var47 = 0.0702625;
                }
            } else {
                var47 = -0.05745542;
            }
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 648.0) {
                    var47 = 0.24651663;
                } else {
                    var47 = 0.09902455;
                }
            } else {
                var47 = -0.055444717;
            }
        }
    } else {
        var47 = -0.05753528;
    }
    double var48;
    if (input[0] < 652.3) {
        if (input[0] < 502.0) {
            if (input[1] < 29.61) {
                if (input[4] < 14.403) {
                    var48 = -0.033362214;
                } else {
                    var48 = 0.067774534;
                }
            } else {
                var48 = -0.05686015;
            }
        } else {
            if (input[2] < 0.0503) {
                var48 = 0.19355647;
            } else {
                var48 = -0.054765344;
            }
        }
    } else {
        var48 = -0.056943286;
    }
    double var49;
    if (input[0] < 652.3) {
        if (input[0] < 502.0) {
            if (input[1] < 29.61) {
                if (input[4] < 14.403) {
                    var49 = -0.03255539;
                } else {
                    var49 = 0.06550392;
                }
            } else {
                var49 = -0.05630331;
            }
        } else {
            if (input[2] < 0.0503) {
                var49 = 0.16154219;
            } else {
                var49 = -0.05411465;
            }
        }
    } else {
        var49 = -0.056388613;
    }
    double var50;
    if (input[0] < 652.3) {
        if (input[0] < 502.0) {
            if (input[1] < 29.61) {
                if (input[4] < 14.403) {
                    var50 = -0.03174243;
                } else {
                    var50 = 0.06345134;
                }
            } else {
                var50 = -0.055779077;
            }
        } else {
            if (input[2] < 0.0503) {
                var50 = 0.13954438;
            } else {
                var50 = -0.053486105;
            }
        }
    } else {
        var50 = -0.055868894;
    }
    double var51;
    if (input[0] < 652.3) {
        if (input[0] < 502.0) {
            if (input[1] < 29.61) {
                if (input[4] < 14.403) {
                    var51 = -0.030909494;
                } else {
                    var51 = 0.06065475;
                }
            } else {
                var51 = -0.05528614;
            }
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 648.0) {
                    var51 = 0.12489972;
                } else {
                    var51 = 0.056765355;
                }
            } else {
                var51 = -0.052876115;
            }
        }
    } else {
        var51 = -0.055379987;
    }
    double var52;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var52 = -0.054836;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 502.0) {
                    var52 = 0.030081926;
                } else {
                    var52 = 0.11120255;
                }
            } else {
                var52 = -0.05240158;
            }
        }
    } else {
        var52 = -0.054921534;
    }
    double var53;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var53 = -0.05439741;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 502.0) {
                    var53 = 0.028730718;
                } else {
                    var53 = 0.101487376;
                }
            } else {
                var53 = -0.05182722;
            }
        }
    } else {
        var53 = -0.054491084;
    }
    double var54;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var54 = -0.053987514;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 502.0) {
                    var54 = 0.028164526;
                } else {
                    var54 = 0.09376417;
                }
            } else {
                var54 = -0.051264804;
            }
        }
    } else {
        var54 = -0.054088462;
    }
    double var55;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var55 = -0.053601384;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 502.0) {
                    var55 = 0.027015185;
                } else {
                    var55 = 0.08736054;
                }
            } else {
                var55 = -0.050712038;
            }
        }
    } else {
        var55 = -0.053711206;
    }
    double var56;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var56 = -0.053240605;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 648.0) {
                    var56 = 0.08258223;
                } else {
                    var56 = 0.03330146;
                }
            } else {
                var56 = -0.050166465;
            }
        }
    } else {
        var56 = -0.053359043;
    }
    double var57;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var57 = -0.052900642;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 502.0) {
                    var57 = 0.023055354;
                } else {
                    var57 = 0.07780552;
                }
            } else {
                var57 = -0.04962557;
            }
        }
    } else {
        var57 = -0.053030092;
    }
    double var58;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var58 = -0.052582778;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 648.0) {
                    var58 = 0.07442854;
                } else {
                    var58 = 0.028302286;
                }
            } else {
                var58 = -0.049086735;
            }
        }
    } else {
        var58 = -0.052722342;
    }
    double var59;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var59 = -0.052283973;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 502.0) {
                    var59 = 0.02048358;
                } else {
                    var59 = 0.07081884;
                }
            } else {
                var59 = -0.048547294;
            }
        }
    } else {
        var59 = -0.05243518;
    }
    double var60;
    if (input[0] < 652.3) {
        if (input[0] < 496.0) {
            var60 = -0.05200232;
        } else {
            if (input[2] < 0.0503) {
                if (input[0] < 648.0) {
                    var60 = 0.06846084;
                } else {
                    var60 = 0.02419445;
                }
            } else {
                var60 = -0.04800455;
            }
        }
    } else {
        var60 = -0.052166093;
    }
    double var61;
    if (input[0] < 648.0) {
        var61 = -0.05815124;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var61 = 0.07368421;
                } else {
                    var61 = 0.3373661;
                }
            } else {
                var61 = -0.056632955;
            }
        } else {
            var61 = -0.05813985;
        }
    }
    double var62;
    if (input[0] < 648.0) {
        var62 = -0.057505656;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var62 = 0.24413832;
                } else {
                    var62 = 0.06348475;
                }
            } else {
                var62 = -0.05592398;
            }
        } else {
            var62 = -0.05749107;
        }
    }
    double var63;
    if (input[0] < 648.0) {
        var63 = -0.056911856;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var63 = 0.051267326;
                } else {
                    var63 = 0.19403084;
                }
            } else {
                var63 = -0.055262316;
            }
        } else {
            var63 = -0.056895513;
        }
    }
    double var64;
    if (input[0] < 648.0) {
        var64 = -0.056357324;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var64 = 0.1619149;
                } else {
                    var64 = 0.045985084;
                }
            } else {
                var64 = -0.054631587;
            }
        } else {
            var64 = -0.056338336;
        }
    }
    double var65;
    if (input[0] < 648.0) {
        var65 = -0.05583593;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var65 = 0.040319543;
                } else {
                    var65 = 0.13999283;
                }
            } else {
                var65 = -0.054025497;
            }
        } else {
            var65 = -0.055815663;
        }
    }
    double var66;
    if (input[0] < 648.0) {
        var66 = -0.05534634;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var66 = 0.123772815;
                } else {
                    var66 = 0.03646495;
                }
            } else {
                var66 = -0.05344061;
            }
        } else {
            var66 = -0.055324372;
        }
    }
    double var67;
    if (input[0] < 648.0) {
        var67 = -0.054885596;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var67 = 0.031897735;
                } else {
                    var67 = 0.111512065;
                }
            } else {
                var67 = -0.052874476;
            }
        } else {
            var67 = -0.054862;
        }
    }
    double var68;
    if (input[0] < 648.0) {
        var68 = -0.054453313;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var68 = 0.10181164;
                } else {
                    var68 = 0.028640661;
                }
            } else {
                var68 = -0.052324902;
            }
        } else {
            var68 = -0.05442835;
        }
    }
    double var69;
    if (input[0] < 648.0) {
        var69 = -0.05404839;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var69 = 0.02678572;
                } else {
                    var69 = 0.09409233;
                }
            } else {
                var69 = -0.05178975;
            }
        } else {
            var69 = -0.054021157;
        }
    }
    double var70;
    if (input[0] < 648.0) {
        var70 = -0.053669203;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var70 = 0.08778324;
                } else {
                    var70 = 0.021627044;
                }
            } else {
                var70 = -0.051266786;
            }
        } else {
            var70 = -0.053639363;
        }
    }
    double var71;
    if (input[0] < 648.0) {
        var71 = -0.053314377;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var71 = 0.08247598;
                } else {
                    var71 = 0.019913934;
                }
            } else {
                var71 = -0.05075368;
            }
        } else {
            var71 = -0.05328176;
        }
    }
    double var72;
    if (input[0] < 648.0) {
        var72 = -0.052981954;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var72 = 0.019259807;
                } else {
                    var72 = 0.07807968;
                }
            } else {
                var72 = -0.05024795;
            }
        } else {
            var72 = -0.05294725;
        }
    }
    double var73;
    if (input[0] < 648.0) {
        var73 = -0.05267122;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var73 = 0.074284635;
                } else {
                    var73 = 0.015507594;
                }
            } else {
                var73 = -0.04974708;
            }
        } else {
            var73 = -0.052633423;
        }
    }
    double var74;
    if (input[0] < 648.0) {
        var74 = -0.052379902;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 652.3) {
                    var74 = 0.015961291;
                } else {
                    var74 = 0.07105741;
                }
            } else {
                var74 = -0.049248427;
            }
        } else {
            var74 = -0.052339524;
        }
    }
    double var75;
    if (input[0] < 648.0) {
        var75 = -0.052106857;
    } else {
        if (input[0] < 804.2) {
            if (input[2] < 0.0503) {
                if (input[0] < 798.4) {
                    var75 = 0.068242975;
                } else {
                    var75 = 0.011865433;
                }
            } else {
                var75 = -0.048749305;
            }
        } else {
            var75 = -0.052063044;
        }
    }
    double var76;
    if (input[0] < 798.4) {
        var76 = -0.058188718;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 999.3) {
                if (input[0] < 804.2) {
                    var76 = 0.057798166;
                } else {
                    var76 = 0.34609604;
                }
            } else {
                if (input[0] < 1003.4) {
                    var76 = 0.04628099;
                } else {
                    var76 = -0.05739954;
                }
            }
        } else {
            if (input[2] < 0.0503) {
                var76 = 0.005785123;
            } else {
                var76 = -0.05794354;
            }
        }
    }
    double var77;
    if (input[0] < 798.4) {
        var77 = -0.057546318;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 999.3) {
                if (input[0] < 804.2) {
                    var77 = 0.055885445;
                } else {
                    var77 = 0.24809225;
                }
            } else {
                if (input[0] < 1003.4) {
                    var77 = 0.04501212;
                } else {
                    var77 = -0.056732215;
                }
            }
        } else {
            if (input[2] < 0.0503) {
                var77 = 0.005717898;
            } else {
                var77 = -0.05728321;
            }
        }
    }
    double var78;
    if (input[0] < 798.4) {
        var78 = -0.05695429;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 999.3) {
                if (input[0] < 804.2) {
                    var78 = 0.051725138;
                } else {
                    var78 = 0.19607133;
                }
            } else {
                if (input[0] < 1003.4) {
                    var78 = 0.041864388;
                } else {
                    var78 = -0.05610602;
                }
            }
        } else {
            if (input[2] < 0.0503) {
                var78 = 0.0054644817;
            } else {
                var78 = -0.05667609;
            }
        }
    }
    double var79;
    if (input[0] < 798.4) {
        var79 = -0.05640179;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 1003.4) {
                if (input[0] < 999.3) {
                    var79 = 0.16278034;
                } else {
                    var79 = 0.040547036;
                }
            } else {
                var79 = -0.055516727;
            }
        } else {
            if (input[2] < 0.0503) {
                var79 = 0.0054447087;
            } else {
                var79 = -0.05610716;
            }
        }
    }
    double var80;
    if (input[0] < 798.4) {
        var80 = -0.055881985;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 1003.4) {
                if (input[0] < 999.3) {
                    var80 = 0.1404534;
                } else {
                    var80 = 0.039110366;
                }
            } else {
                var80 = -0.05495582;
            }
        } else {
            if (input[2] < 0.0503) {
                var80 = 0.0052854707;
            } else {
                var80 = -0.05557094;
            }
        }
    }
    double var81;
    if (input[0] < 798.4) {
        var81 = -0.05539484;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 1003.4) {
                if (input[0] < 804.2) {
                    var81 = 0.03522944;
                } else {
                    var81 = 0.12422716;
                }
            } else {
                var81 = -0.054416735;
            }
        } else {
            if (input[2] < 0.0503) {
                var81 = 0.005340203;
            } else {
                var81 = -0.055064697;
            }
        }
    }
    double var82;
    if (input[0] < 798.4) {
        var82 = -0.054936916;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 1003.4) {
                if (input[0] < 999.3) {
                    var82 = 0.11195308;
                } else {
                    var82 = 0.03129604;
                }
            } else {
                var82 = -0.05390435;
            }
        } else {
            if (input[2] < 0.0503) {
                var82 = 0.0052746865;
            } else {
                var82 = -0.05458662;
            }
        }
    }
    double var83;
    if (input[0] < 798.4) {
        var83 = -0.05450784;
    } else {
        if (input[2] < 0.0487) {
            if (input[0] < 1003.4) {
                if (input[0] < 804.2) {
                    var83 = 0.02858837;
                } else {
                    var83 = 0.102294184;
                }
            } else {
                var83 = -0.053410675;
            }
        } else {
            if (input[2] < 0.0503) {
                var83 = 0.005475802;
            } else {
                var83 = -0.054135174;
            }
        }
    }
    double var84;
    if (input[0] < 798.4) {
        var84 = -0.054105993;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 804.2) {
                    var84 = 0.020346068;
                } else {
                    var84 = 0.094606236;
                }
            } else {
                var84 = -0.05300997;
            }
        } else {
            var84 = -0.053708907;
        }
    }
    double var85;
    if (input[0] < 798.4) {
        var85 = -0.053730648;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 804.2) {
                    var85 = 0.020216985;
                } else {
                    var85 = 0.08827544;
                }
            } else {
                var85 = -0.05255537;
            }
        } else {
            var85 = -0.053306263;
        }
    }
    double var86;
    if (input[0] < 798.4) {
        var86 = -0.05337974;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 999.3) {
                    var86 = 0.08302914;
                } else {
                    var86 = 0.01805155;
                }
            } else {
                var86 = -0.052114755;
            }
        } else {
            var86 = -0.052925635;
        }
    }
    double var87;
    if (input[0] < 798.4) {
        var87 = -0.053052116;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 804.2) {
                    var87 = 0.014966264;
                } else {
                    var87 = 0.078670815;
                }
            } else {
                var87 = -0.05169163;
            }
        } else {
            var87 = -0.052565303;
        }
    }
    double var88;
    if (input[0] < 798.4) {
        var88 = -0.052746594;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 999.3) {
                    var88 = 0.07492506;
                } else {
                    var88 = 0.014615047;
                }
            } else {
                var88 = -0.051278383;
            }
        } else {
            var88 = -0.052223474;
        }
    }
    double var89;
    if (input[0] < 798.4) {
        var89 = -0.052461095;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 804.2) {
                    var89 = 0.011749878;
                } else {
                    var89 = 0.07176876;
                }
            } else {
                var89 = -0.050878264;
            }
        } else {
            var89 = -0.05189827;
        }
    }
    double var90;
    if (input[0] < 798.4) {
        var90 = -0.052194424;
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 1003.4) {
                if (input[0] < 999.3) {
                    var90 = 0.06898453;
                } else {
                    var90 = 0.011808245;
                }
            } else {
                var90 = -0.05048401;
            }
        } else {
            var90 = -0.051587787;
        }
    }
    double var91;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var91 = -0.058169294;
            } else {
                if (input[0] < 708.8) {
                    var91 = -0.0000000010979803;
                } else {
                    var91 = 0.057798166;
                }
            }
        } else {
            var91 = 0.34149572;
        }
    } else {
        var91 = 0.34877226;
    }
    double var92;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var92 = -0.057529446;
            } else {
                if (input[0] < 738.2) {
                    var92 = -0.004435265;
                } else {
                    var92 = 0.06869655;
                }
            }
        } else {
            if (input[0] < 1003.4) {
                var92 = 0.09759425;
            } else {
                var92 = 0.24814613;
            }
        }
    } else {
        var92 = 0.24906754;
    }
    double var93;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var93 = -0.056939602;
            } else {
                if (input[0] < 738.2) {
                    var93 = -0.003664686;
                } else {
                    var93 = 0.064175285;
                }
            }
        } else {
            var93 = 0.19485883;
        }
    } else {
        var93 = 0.19657545;
    }
    double var94;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var94 = -0.056387194;
            } else {
                if (input[0] < 738.2) {
                    var94 = -0.0033340931;
                } else {
                    var94 = 0.06044781;
                }
            }
        } else {
            if (input[3] < 53.5) {
                var94 = 0.05087479;
            } else {
                var94 = 0.16332418;
            }
        }
    } else {
        var94 = 0.16379045;
    }
    double var95;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var95 = -0.05586789;
            } else {
                if (input[0] < 738.2) {
                    var95 = -0.0025696007;
                } else {
                    var95 = 0.056588132;
                }
            }
        } else {
            if (input[0] < 1003.4) {
                if (input[2] < -0.014) {
                    var95 = 0.09279921;
                } else {
                    var95 = 0.005420882;
                }
            } else {
                var95 = 0.14142935;
            }
        }
    } else {
        var95 = 0.14132187;
    }
    double var96;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var96 = -0.055380326;
            } else {
                if (input[0] < 738.2) {
                    var96 = -0.0017540649;
                } else {
                    var96 = 0.053402305;
                }
            }
        } else {
            if (input[3] < 53.5) {
                var96 = 0.04161634;
            } else {
                var96 = 0.12472268;
            }
        }
    } else {
        var96 = 0.12498869;
    }
    double var97;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var97 = -0.05492214;
            } else {
                if (input[0] < 770.6) {
                    var97 = -0.0067806826;
                } else {
                    var97 = 0.06564852;
                }
            }
        } else {
            if (input[0] < 1003.4) {
                if (input[2] < -0.014) {
                    var97 = 0.081050806;
                } else {
                    var97 = 0.0012638652;
                }
            } else {
                var97 = 0.11271135;
            }
        }
    } else {
        var97 = 0.11261882;
    }
    double var98;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var98 = -0.054491807;
            } else {
                if (input[0] < 770.6) {
                    var98 = -0.0057732947;
                } else {
                    var98 = 0.061847378;
                }
            }
        } else {
            if (input[3] < 53.5) {
                var98 = 0.03454445;
            } else {
                var98 = 0.102729276;
            }
        }
    } else {
        var98 = 0.102960624;
    }
    double var99;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var99 = -0.05408884;
            } else {
                if (input[0] < 770.6) {
                    var99 = -0.0050859833;
                } else {
                    var99 = 0.057951063;
                }
            }
        } else {
            if (input[3] < 53.5) {
                var99 = 0.032155093;
            } else {
                var99 = 0.094987504;
            }
        }
    } else {
        var99 = 0.09524467;
    }
    double var100;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var100 = -0.05371164;
            } else {
                if (input[0] < 770.6) {
                    var100 = -0.004391493;
                } else {
                    var100 = 0.055435378;
                }
            }
        } else {
            if (input[0] < 1003.4) {
                if (input[2] < -0.014) {
                    var100 = 0.06882909;
                } else {
                    var100 = -0.0042726076;
                }
            } else {
                var100 = 0.08898186;
            }
        }
    } else {
        var100 = 0.08896568;
    }
    double var101;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var101 = -0.05335888;
            } else {
                if (input[0] < 770.6) {
                    var101 = -0.0038004604;
                } else {
                    var101 = 0.05277745;
                }
            }
        } else {
            if (input[3] < 53.5) {
                var101 = 0.027053377;
            } else {
                var101 = 0.083493076;
            }
        }
    } else {
        var101 = 0.08378107;
    }
    double var102;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var102 = -0.053029;
            } else {
                if (input[0] < 770.6) {
                    var102 = -0.002961127;
                } else {
                    var102 = 0.05050257;
                }
            }
        } else {
            if (input[0] < 1003.4) {
                if (input[2] < -0.014) {
                    var102 = 0.062949054;
                } else {
                    var102 = -0.0066861743;
                }
            } else {
                var102 = 0.07938158;
            }
        }
    } else {
        var102 = 0.07944505;
    }
    double var103;
    if (input[2] < 0.0503) {
        if (input[0] < 999.3) {
            if (input[2] < 0.0494) {
                var103 = -0.052720584;
            } else {
                if (input[0] < 770.6) {
                    var103 = -0.002378432;
                } else {
                    var103 = 0.04864774;
                }
            }
        } else {
            if (input[3] < 53.5) {
                var103 = 0.02245141;
            } else {
                var103 = 0.07541846;
            }
        }
    } else {
        var103 = 0.075784646;
    }
    double var104;
    if (input[2] < 0.0494) {
        if (input[0] < 999.3) {
            var104 = -0.05243194;
        } else {
            if (input[0] < 1003.4) {
                if (input[2] < -0.014) {
                    var104 = 0.058221083;
                } else {
                    var104 = -0.008678987;
                }
            } else {
                var104 = 0.0725155;
            }
        }
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 770.6) {
                var104 = -0.0018069966;
            } else {
                var104 = 0.051477313;
            }
        } else {
            var104 = 0.07266662;
        }
    }
    double var105;
    if (input[2] < 0.0494) {
        if (input[0] < 999.3) {
            var105 = -0.052161973;
        } else {
            if (input[3] < 53.5) {
                var105 = 0.018442104;
            } else {
                var105 = 0.069520354;
            }
        }
    } else {
        if (input[2] < 0.0503) {
            if (input[0] < 770.6) {
                var105 = -0.0009935123;
            } else {
                var105 = 0.04949343;
            }
        } else {
            var105 = 0.06998979;
        }
    }
    double logits[7] = {0.5 + (var1 + var2 + var3 + var4 + var5 + var6 + var7 + var8 + var9 + var10 + var11 + var12 + var13 + var14 + var15), 0.5 + (var16 + var17 + var18 + var19 + var20 + var21 + var22 + var23 + var24 + var25 + var26 + var27 + var28 + var29 + var30), 0.5 + (var31 + var32 + var33 + var34 + var35 + var36 + var37 + var38 + var39 + var40 + var41 + var42 + var43 + var44 + var45), 0.5 + (var46 + var47 + var48 + var49 + var50 + var51 + var52 + var53 + var54 + var55 + var56 + var57 + var58 + var59 + var60), 0.5 + (var61 + var62 + var63 + var64 + var65 + var66 + var67 + var68 + var69 + var70 + var71 + var72 + var73 + var74 + var75), 0.5 + (var76 + var77 + var78 + var79 + var80 + var81 + var82 + var83 + var84 + var85 + var86 + var87 + var88 + var89 + var90), 0.5 + (var91 + var92 + var93 + var94 + var95 + var96 + var97 + var98 + var99 + var100 + var101 + var102 + var103 + var104 + var105)};
    softmax(logits, 7, var0);
    memcpy(output, var0, 7 * sizeof(double));
}


#endif // XGBOOST_MODEL_H
