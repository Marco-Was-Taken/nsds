package com.polimi.spark.template;

import org.apache.spark.SparkConf;
import org.apache.spark.api.java.JavaPairRDD;
import org.apache.spark.api.java.Optional;
import org.apache.spark.api.java.function.Function3;
import org.apache.spark.streaming.Durations;
import org.apache.spark.streaming.State;
import org.apache.spark.streaming.StateSpec;
import org.apache.spark.streaming.api.java.JavaDStream;
import org.apache.spark.streaming.api.java.JavaMapWithStateDStream;
import org.apache.spark.streaming.api.java.JavaPairDStream;
import org.apache.spark.streaming.api.java.JavaReceiverInputDStream;
import org.apache.spark.streaming.api.java.JavaStreamingContext;
import scala.Tuple2;

import java.util.ArrayList;
import java.util.Arrays;

/**
 * Lecture 3 (spark_03_stream.pdf, slides 5-17) — Classic Spark Streaming (DStream API) Template.
 *
 * <p>Demonstrates:
 * <ul>
 *   <li>Micro-batch discretization via {@link JavaStreamingContext} (requires at least {@code local[2]}:
 *       1 thread for the receiver + at least 1 thread for processing).</li>
 *   <li>Mode {@code stateless}: word count computed independently on each micro-batch RDD.</li>
 *   <li>Mode {@code stateful}: cumulative word count preserved across batches via {@code updateStateByKey}
 *       (requires checkpointing!).</li>
 *   <li>Mode {@code mapwithstate}: more efficient stateful cumulative count via {@code mapWithState} + {@link StateSpec}
 *       (requires checkpointing!).</li>
 *   <li>Mode {@code window}: sliding window word count via {@code reduceByKeyAndWindow}
 *       (window length and sliding interval MUST be multiples of the batch interval).</li>
 * </ul>
 *
 * <p>Usage: start a TCP server first (e.g., {@code wsl nc -lk 9999}), then run with args:
 * {@code [stateless|stateful|mapwithstate|window] [host=localhost] [port=9999]}.
 */
public class DStreamTemplate {

    public static void main(String[] args) throws InterruptedException {
        final String mode = args.length > 0 ? args[0].toLowerCase() : "stateless";
        final String host = args.length > 1 ? args[1] : "localhost";
        final int port = args.length > 2 ? Integer.parseInt(args[2]) : 9999;

        // IMPORTANT: With a socket receiver, master MUST have at least 2 threads (local[2] or higher).
        SparkConf conf = new SparkConf()
                .setAppName("DStreamTemplate-" + mode)
                .setMaster("local[4]")
                .set("spark.driver.host", "127.0.0.1")
                .set("spark.driver.bindAddress", "127.0.0.1");

        // Batch interval = 5 seconds (each RDD in the DStream collects 5 seconds of input data)
        JavaStreamingContext ssc = new JavaStreamingContext(conf, Durations.seconds(5));
        ssc.sparkContext().setLogLevel("WARN");

        JavaReceiverInputDStream<String> lines = ssc.socketTextStream(host, port);
        JavaDStream<String> words = lines
                .flatMap(line -> Arrays.asList(line.split("\\s+")).iterator())
                .filter(w -> !w.isEmpty());
        JavaPairDStream<String, Integer> pairs = words.mapToPair(w -> new Tuple2<>(w, 1));

        switch (mode) {
            case "stateful":
                // updateStateByKey requires a checkpoint directory for fault-tolerant state recovery
                ssc.checkpoint("checkpoint/dstream-stateful");
                JavaPairDStream<String, Integer> runningCounts = pairs.updateStateByKey(
                        (newValues, prevState) -> {
                            int sum = prevState.orElse(0);
                            for (int v : newValues) {
                                sum += v;
                            }
                            return Optional.of(sum);
                        }
                );
                runningCounts.print();
                break;

            case "mapwithstate":
                // More efficient incremental state update than updateStateByKey (also requires checkpointing)
                ssc.checkpoint("checkpoint/dstream-mapwithstate");
                JavaPairRDD<String, Integer> initialRdd = ssc.sparkContext().parallelizePairs(new ArrayList<>());
                Function3<String, Optional<Integer>, State<Integer>, Tuple2<String, Integer>> stateFunc =
                        (word, count, state) -> {
                            int sum = count.orElse(0) + (state.exists() ? state.get() : 0);
                            state.update(sum);
                            return new Tuple2<>(word, sum);
                        };
                JavaMapWithStateDStream<String, Integer, Integer, Tuple2<String, Integer>> mappedState =
                        pairs.mapWithState(StateSpec.function(stateFunc).initialState(initialRdd));
                mappedState.print();
                break;

            case "window":
                // Window length = 15s (3 x 5s batch), Sliding interval = 10s (2 x 5s batch)
                // Both parameters MUST be integer multiples of the batch interval!
                JavaPairDStream<String, Integer> windowedCounts = pairs.reduceByKeyAndWindow(
                        Integer::sum,
                        Durations.seconds(15),
                        Durations.seconds(10)
                );
                windowedCounts.print();
                break;

            case "stateless":
            default:
                // Word count computed separately on each micro-batch RDD
                JavaPairDStream<String, Integer> batchCounts = pairs.reduceByKey(Integer::sum);
                batchCounts.print();
                break;
        }

        System.out.printf("Starting DStream [%s] listening on %s:%d (batch=5s)...%n", mode, host, port);
        ssc.start();
        ssc.awaitTermination();
    }
}
