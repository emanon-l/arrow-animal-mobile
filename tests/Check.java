package cn.jieguo.mobile;

import java.io.*;
import java.nio.file.*;

public final class Check {
    public static void main(String[] args)throws Exception{
        int total=0;
        try(BufferedReader in=Files.newBufferedReader(Paths.get("build/vectors.txt"))){
            String line;
            while((line=in.readLine())!=null){
                String[] parts=line.split(" ");
                long room=Engine.open(Files.readString(Paths.get("assets/levels/"+parts[0]+".json")));
                if(room==0)throw new AssertionError("Failed to open "+parts[0]);
                for(int i=1;i<parts.length;i++){
                    String[] pair=parts[i].split(":");
                    int code=Engine.play(room,Integer.parseInt(pair[0]));
                    if(code!=Integer.parseInt(pair[1]))throw new AssertionError(line.substring(0,Math.min(100,line.length()))+" #"+i+" got "+code+" expected "+pair[1]);
                    total++;
                }
                Engine.close(room);
            }
        }
        System.out.println("JNI / C: "+total+" matching moves and blocks");
    }
}
