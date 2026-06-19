multiclass AA {
    def AA1 {
        int opcode = 1;
    }

    def AA2 {
        int opcode = 2;
    }
}

multiclass BB {
    defm BB1 : AA;

    def BB2 {
        int opcode = 3;
    }
}

defm bb : BB;

