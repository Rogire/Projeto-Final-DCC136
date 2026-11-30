#ifndef ALGORITHMS_H
#define ALGORITHMS_H

template <typename K>

class algorithms{
    public:
        algorithms(K Sol): sol(Sol){};
        void solve();

        double FO(){
            FOcount+=1;
            return 0.0;
        };
        
        double Gt(int* c, int cn, int* t, int tn){
            double sum = 0;
            for(int i{0};i<cn;i++)
                for(int j{0};j<tn;j++)  
                    sum+=c[j]*t[j];
            return sum;
        };

        double gap(double FOm,double BKS){
            return ((FOm-BKS)/BKS)*100;
        };
        
    private:
        K sol;
        int FOcount=0;
};

#endif