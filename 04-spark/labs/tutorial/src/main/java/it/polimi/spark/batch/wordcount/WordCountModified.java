package it.polimi.spark.batch.wordcount;

import com.fasterxml.jackson.databind.util.ArrayIterator;
import it.polimi.spark.common.Consts;
import org.apache.spark.SparkConf;
import org.apache.spark.api.java.JavaRDD;
import org.apache.spark.api.java.JavaSparkContext;
import scala.Tuple2;

import java.util.Arrays;

public class WordCountModified {

    public static void main(String[] args) {
        final String master = args.length > 0 ? args[0] : Consts.MASTER_ADDR_DEFAULT;
        final String filePath = args.length > 1 ? args[1] : Consts.FILE_PATH_DEFAULT;

        final SparkConf conf = new SparkConf().setMaster(master).setAppName("WordCount");
        final JavaSparkContext sc = new JavaSparkContext(conf);
        sc.setLogLevel("ERROR");

        final JavaRDD<String> lines = sc.textFile(filePath + "files/wordcount/in.txt");

        // Q1. For each character, compute the number of words starting with that character
        lines.flatMap(line -> Arrays.asList(line.split(" ")).iterator())
                .mapToPair(t -> new Tuple2<>(t.charAt(0), 1))
                .reduceByKey(Integer::sum)
                .foreach(System.out::println);


        // Q2. For each character, compute the number of lines starting with that character

        lines.map(line -> line.charAt(0))
            .mapToPair(t -> new Tuple2<>(t,1))
            .reduceByKey(Integer::sum)
            .foreach(System.out::println);

        // Q3. Compute the average number of characters in each line

        Integer sum =
                lines.flatMap(line -> Arrays.asList(line.split(" ")).iterator())
                        .map(String::length)
                        .reduce(Integer::sum);

        float average = (float) sum / lines.count();


        sc.close();
    }

}