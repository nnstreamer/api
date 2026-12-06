/* SPDX-License-Identifier: Apache-2.0 */
/**
 * Copyright (c) 2023 Samsung Electronics Co., Ltd. All Rights Reserved.
 *
 * @file        ml-api-service-extension.h
 * @date        1 September 2023
 * @brief       ML service extension C-API.
 * @see         https://github.com/nnstreamer/api
 * @author      Jaeyun Jung <jy1210.jung@samsung.com>
 * @bug         No known bugs except for NYI items
 *
 * @details
 * The ml-service extension runs a neural network model or a pipeline in the
 * calling process, described by a configuration file given to ml_service_new().
 * Applications do not call the functions in this header. They call the public
 * ml_service_*() functions of ml-api-service.h, which validate the handle and
 * the pointer arguments, then dispatch to the function here when the handle
 * type is ML_SERVICE_TYPE_EXTENSION:
 *
 *  | Public API                          | Extension function                             |
 *  |-------------------------------------|------------------------------------------------|
 *  | ml_service_new()                    | _ml_service_extension_create()                 |
 *  | ml_service_destroy()                | _ml_service_extension_destroy()                |
 *  | ml_service_start()                  | _ml_service_extension_start()                  |
 *  | ml_service_stop()                   | _ml_service_extension_stop()                   |
 *  | ml_service_get_input_information()  | _ml_service_extension_get_input_information()  |
 *  | ml_service_get_output_information() | _ml_service_extension_get_output_information() |
 *  | ml_service_set_information()        | _ml_service_extension_set_information()        |
 *  | ml_service_request()                | _ml_service_extension_request()                |
 *
 * ml_service_new() selects the extension when the top-level JSON object of the
 * configuration has a "single" or a "pipeline" member. These take precedence
 * over an "offloading" member, and "single" takes precedence over "pipeline":
 * only one of them is used, and the others are ignored without an error.
 *  - "single": opens a model with ml_single_open_with_option(). The model is
 *    given by "model" (a path, or an array of paths) or by "key" (the name of
 *    a model registered with ml_service_model_register(); its activated
 *    version is used). Optional members: "framework", "input_info",
 *    "output_info", "custom", "invoke_dynamic", "invoke_async", and "profile"
 *    or "latency".
 *  - "pipeline": constructs a pipeline from "description" (a pipeline
 *    description string) or from "key" (the name of a pipeline registered with
 *    ml_service_pipeline_set()). "input_node" and "output_node" list the
 *    appsrc and tensor_sink elements, each with its "name" in the description
 *    and its tensors "info".
 *  - Both types accept "max_input" (or its alias "input_queue_size") and
 *    "timeout" inside the "single" or "pipeline" object, as strings; see
 *    _ml_service_extension_set_information().
 *  - The optional top-level "information" object holds name-value strings,
 *    which ml_service_new() applies like ml_service_set_information() after
 *    the extension is created.
 *
 * A configuration for a single model:
 * @code
 * {
 *   "single" : {
 *     "framework" : "tensorflow-lite",
 *     "model" : ["/path/to/mobilenet_v1_1.0_224_quant.tflite"],
 *     "input_info" : [ { "type" : "uint8", "dimension" : "3:224:224:1" } ],
 *     "output_info" : [ { "type" : "uint8", "dimension" : "1001:1" } ]
 *   },
 *   "information" : { "max_input" : "5", "threshold" : "0.5" }
 * }
 * @endcode
 *
 * A configuration for a pipeline:
 * @code
 * {
 *   "pipeline" : {
 *     "description" : "appsrc name=input_img caps=other/tensors,num_tensors=1,format=static,types=uint8,dimensions=3:224:224:1,framerate=0/1 ! tensor_filter framework=tensorflow-lite model=/path/to/mobilenet_v1_1.0_224_quant.tflite ! tensor_sink name=result_clf",
 *     "input_node" : [
 *       { "name" : "input_img", "info" : [ { "type" : "uint8", "dimension" : "3:224:224:1" } ] }
 *     ],
 *     "output_node" : [
 *       { "name" : "result_clf", "info" : [ { "type" : "uint8", "dimension" : "1001:1" } ] }
 *     ]
 *   }
 * }
 * @endcode
 *
 * How it differs from the similar APIs:
 *  - ml_single_invoke() blocks the caller until the model produces the output
 *    and returns it. The extension's ml_service_request() copies the input
 *    into a queue and returns at once; a thread of the extension invokes the
 *    model and the output arrives as an ML_SERVICE_EVENT_NEW_DATA event.
 *  - ml_service_query_request() sends the input to a remote query server and
 *    waits for the output. The extension processes the data in the calling
 *    process and never returns the output to the caller of the request.
 *  - ml_pipeline_src_input_data() takes the data and frees it according to
 *    its buffer policy. The extension's request copies the data; the caller
 *    keeps its handle.
 *  - ml_service_pipeline_launch() runs a pipeline registered in the ML agent
 *    (the service daemon). An extension pipeline runs in the calling process.
 *  - For an offloading handle (a configuration with an "offloading" member
 *    and neither "single" nor "pipeline"), ml_service_request() dispatches
 *    to _ml_service_offloading_request() instead, where name is the service
 *    key and the data is sent to a remote peer.
 *
 * Threads and events:
 *  - _ml_service_extension_create() starts one message thread per handle,
 *    named "ml-ext-msg-" and the process ID. It takes the requests out of the
 *    queue in the order they were made, one at a time, and runs until the
 *    handle is destroyed. ml_service_start() and ml_service_stop() do not
 *    start or stop it.
 *  - Single type: the message thread calls ml_single_invoke() and emits
 *    ML_SERVICE_EVENT_NEW_DATA with the output and no "name" field. If the
 *    invoke fails, it emits ML_SERVICE_EVENT_MESSAGE with "type" set to
 *    "invoke-failure". With "invoke_async" set to "true", the sub-plugin may
 *    also emit outputs from its own thread through its asynchronous callback;
 *    how many NEW_DATA events one request produces then depends on the
 *    sub-plugin.
 *  - Pipeline type: the message thread pushes the data into the named appsrc.
 *    If that fails, it emits ML_SERVICE_EVENT_MESSAGE with "type" set to
 *    "push-failure". Each tensor_sink listed in "output_node" emits
 *    ML_SERVICE_EVENT_NEW_DATA from the pipeline's streaming thread, with
 *    "name" set to the name of the output node. The "nnstreamer-message"
 *    application messages that elements post on the pipeline bus are also
 *    passed on as ML_SERVICE_EVENT_MESSAGE.
 *  - The event callback is therefore not called in the thread that made the
 *    request. The event data is valid only during the callback.
 *  - Events are delivered only while a callback is set. The callback can be
 *    set only after ml_service_new() returns, so the outputs of a pipeline
 *    whose source is not an appsrc (a camera, for example) may be lost until
 *    then. ml_service_destroy() unsets the callback before it releases the
 *    extension, so no new event is delivered once it has started; a callback
 *    that is already running finishes first.
 *
 * Example of the application-level usage:
 * @code
 * static void
 * _event_cb (ml_service_event_e event, ml_information_h event_data, void *user_data)
 * {
 *   ml_tensors_data_h output;
 *   char *name = NULL;
 *
 *   if (event != ML_SERVICE_EVENT_NEW_DATA)
 *     return;
 *
 *   // "name" is the output node of a pipeline; a single model has no "name".
 *   ml_information_get (event_data, "name", (void **) &name);
 *   ml_information_get (event_data, "data", (void **) &output);
 *   // Copy what is needed; output is released when this callback returns.
 * }
 *
 * ml_service_h handle;
 * ml_tensors_info_h info;
 * ml_tensors_data_h input;
 *
 * ml_service_new ("/path/to/pipeline.conf", &handle);  // pipeline is started
 * ml_service_set_event_cb (handle, _event_cb, NULL);
 *
 * ml_service_get_input_information (handle, "input_img", &info);
 * ml_tensors_data_create (info, &input);
 * // ... fill input with ml_tensors_data_set_tensor_data () ...
 *
 * // Returns once the data is queued. ML_ERROR_STREAMS_PIPE: the queue is full.
 * ml_service_request (handle, "input_img", input);
 * ml_tensors_data_destroy (input);  // the request keeps its own copy
 *
 * // ... outputs arrive in _event_cb ...
 *
 * ml_tensors_info_destroy (info);
 * ml_service_destroy (handle);  // not from _event_cb
 * @endcode
 */
#ifndef __ML_API_SERVICE_EXTENSION_H__
#define __ML_API_SERVICE_EXTENSION_H__

#include "ml-api-service-private.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/**
 * @brief Internal function to create ml-service extension.
 * @details Called by ml_service_new() when the configuration has a "single" or
 *          a "pipeline" member. It parses that member, opens the model or
 *          constructs the pipeline, and starts the message thread. A pipeline
 *          is started here (ml_pipeline_start()) to check its description, so
 *          ml_service_start() is not needed before the first request.
 *          ml_pipeline_start() requests the change to the playing state and
 *          may return before the change completes; a request made before that
 *          is still queued, and if pushing it fails, the failure is reported
 *          as a "push-failure" message event, not as a return value.
 *          The function returns after the message thread has started.
 * @remarks The extension data is attached to @a mls->priv even when this
 *          function fails, so the caller must release it with
 *          _ml_service_extension_destroy() on failure as well;
 *          ml_service_new() does so through _ml_service_destroy_internal().
 * @param[in] mls The ml-service handle, created with the type
 *            ML_SERVICE_TYPE_EXTENSION and with no private data yet.
 * @param[in] object The top-level JSON object of the configuration. It is not
 *            kept after the return.
 * @return @c 0 on success. Otherwise a negative error value.
 * @retval #ML_ERROR_NONE Successful.
 * @retval #ML_ERROR_INVALID_PARAMETER The configuration has neither "single"
 *         nor "pipeline", has no model or pipeline description, or has an
 *         input/output node without a name or "info", with a duplicated name,
 *         or with a name not found in the pipeline.
 * @retval #ML_ERROR_OUT_OF_MEMORY Failed to allocate required memory.
 * @retval #ML_ERROR_STREAMS_PIPE Failed to construct or start the pipeline.
 * @return Other error values of ml_single_open_with_option() (which also
 *         reports a model that cannot be opened, for example with
 *         ML_ERROR_INVALID_PARAMETER), ml_service_model_get_activated(),
 *         ml_service_pipeline_get() and the pipeline construction are passed
 *         on, for example ML_ERROR_NOT_SUPPORTED or
 *         ML_ERROR_PERMISSION_DENIED.
 */
int _ml_service_extension_create (ml_service_s *mls, JsonObject *object);

/**
 * @brief Internal function to release ml-service extension.
 * @details Called by ml_service_destroy(), and by ml_service_new() when
 *          creating the handle fails. It stops the message thread and waits
 *          for it: if a request is being processed, this waits until that
 *          inference or push ends; if the thread is waiting for a request, this
 *          waits for up to the "timeout" interval (200 ms unless configured),
 *          so a large "timeout" makes destroy slower. Requests still in the
 *          queue are dropped
 *          without being processed. Then it closes the model, or stops and
 *          destroys the pipeline, and sets @a mls->priv to NULL.
 * @remarks Do not call ml_service_destroy() from the event callback: the
 *          callback runs in the message thread or a thread of the pipeline,
 *          and this function waits for those threads to end.
 *          The caller must make sure no other thread uses the handle while it
 *          is destroyed. ml_service_destroy() unsets the event callback before
 *          calling this, so the events produced after that, including the
 *          output of a request still being processed, are not delivered.
 * @param[in] mls The ml-service handle. It is not freed here.
 * @return @c 0 on success. It always returns ML_ERROR_NONE, also when
 *         @a mls->priv is NULL.
 */
int _ml_service_extension_destroy (ml_service_s *mls);

/**
 * @brief Internal function to start ml-service extension.
 * @details Called by ml_service_start().
 *          For the pipeline type, it calls ml_pipeline_start(). The pipeline
 *          has already been started by _ml_service_extension_create(), so this
 *          matters only after ml_service_stop().
 *          For the single type, it does nothing: the model can be invoked as
 *          soon as the handle is created.
 *          It does not affect the message thread or the request queue.
 * @param[in] mls The ml-service handle of an extension.
 * @return @c 0 on success. Otherwise a negative error value.
 * @retval #ML_ERROR_NONE Successful.
 * @retval #ML_ERROR_NOT_SUPPORTED The extension has no valid type.
 * @retval #ML_ERROR_STREAMS_PIPE Failed to start the pipeline.
 */
int _ml_service_extension_start (ml_service_s *mls);

/**
 * @brief Internal function to stop ml-service extension.
 * @details Called by ml_service_stop().
 *          For the pipeline type, it calls ml_pipeline_stop(), which pauses
 *          the pipeline. For the single type, it does nothing.
 *          This does not stop the message thread or reject requests:
 *          ml_service_request() still queues the data, and the message thread
 *          still invokes the model (single type) or pushes the data into the
 *          input node (pipeline type).
 * @param[in] mls The ml-service handle of an extension.
 * @return @c 0 on success. Otherwise a negative error value.
 * @retval #ML_ERROR_NONE Successful.
 * @retval #ML_ERROR_NOT_SUPPORTED The extension has no valid type.
 * @retval #ML_ERROR_STREAMS_PIPE Failed to stop the pipeline.
 */
int _ml_service_extension_stop (ml_service_s *mls);

/**
 * @brief Internal function to get the information of required input data.
 * @details Called by ml_service_get_input_information(), which checks that
 *          @a info is not NULL and sets *@a info to NULL first.
 *          For the single type, @a name is ignored and the input information
 *          of the opened model is returned (ml_single_get_input_info()).
 *          For the pipeline type, @a name must be an input node of the
 *          configuration, and a copy of the "info" of that node in the
 *          configuration is returned. It is not read from the running
 *          pipeline.
 * @remarks On success, the caller owns *@a info and releases it with
 *          ml_tensors_info_destroy().
 * @param[in] mls The ml-service handle of an extension.
 * @param[in] name The name of the input node (pipeline type), or NULL
 *            (single type).
 * @param[out] info The newly created tensors information.
 * @return @c 0 on success. Otherwise a negative error value.
 * @retval #ML_ERROR_NONE Successful.
 * @retval #ML_ERROR_NOT_SUPPORTED The extension has no valid type.
 * @retval #ML_ERROR_INVALID_PARAMETER @a name is not an input node of the
 *         pipeline.
 * @return Other error values of ml_single_get_input_info() are passed on.
 */
int _ml_service_extension_get_input_information (ml_service_s *mls, const char *name, ml_tensors_info_h *info);

/**
 * @brief Internal function to get the information of output data.
 * @details Called by ml_service_get_output_information(), which checks that
 *          @a info is not NULL and sets *@a info to NULL first.
 *          For the single type, @a name is ignored and the output information
 *          of the opened model is returned (ml_single_get_output_info()).
 *          For the pipeline type, @a name must be an output node of the
 *          configuration, and a copy of the "info" of that node in the
 *          configuration is returned. It is not read from the running
 *          pipeline.
 * @remarks On success, the caller owns *@a info and releases it with
 *          ml_tensors_info_destroy(). On failure, *@a info is NULL.
 * @param[in] mls The ml-service handle of an extension.
 * @param[in] name The name of the output node (pipeline type), or NULL
 *            (single type).
 * @param[out] info The newly created tensors information.
 * @return @c 0 on success. Otherwise a negative error value.
 * @retval #ML_ERROR_NONE Successful.
 * @retval #ML_ERROR_NOT_SUPPORTED The extension has no valid type.
 * @retval #ML_ERROR_INVALID_PARAMETER @a name is not an output node of the
 *         pipeline.
 * @return Other error values of ml_single_get_output_info() are passed on.
 */
int _ml_service_extension_get_output_information (ml_service_s *mls, const char *name, ml_tensors_info_h *info);

/**
 * @brief Internal function to set the information for ml-service extension.
 * @details Applies the extension options among the name-value pairs given to
 *          ml_service_set_information() or listed in the "information" object
 *          of the configuration, and the options in the "single" or
 *          "pipeline" object. The names are compared without case:
 *           - "max_input" or "input_queue_size": the number of requests that
 *             may wait in the queue, not counting the one being processed.
 *             When the queue holds that many, ml_service_request() fails with
 *             ML_ERROR_STREAMS_PIPE. 0 means no limit. The default is 5.
 *           - "timeout": how long, in milliseconds, the message thread waits
 *             for a request before it checks whether the handle is being
 *             destroyed. The default is 200. Keep it above 0: with 0 the
 *             thread polls the queue without waiting.
 *          The values are read as base-10 unsigned numbers; text that is not
 *          a number reads as 0. A new value applies to the next request or the
 *          next wait. Other names are ignored here.
 *          ml_service_set_information() stores every pair, including these,
 *          in the handle (under the handle lock) before calling this, so
 *          ml_service_get_information() returns the value as given.
 *          The options inside the "single" or "pipeline" object are applied
 *          only here and are not stored in the handle. The "information"
 *          object is applied after them, so when both set the same option,
 *          the value in "information" is used.
 * @param[in] mls The ml-service handle of an extension.
 * @param[in] name The name of the information. It must not be NULL.
 * @param[in] value The value as a string. It must not be NULL.
 * @return It always returns ML_ERROR_NONE.
 */
int _ml_service_extension_set_information (ml_service_s *mls, const char *name, const char *value);

/**
 * @brief Internal function to add an input data to process the model in ml-service extension handle.
 * @details Called by ml_service_request(), which checks that @a data is not
 *          NULL. It copies @a data into a new message, appends the message to
 *          the queue of the message thread and returns; it does not wait for
 *          the model or the pipeline. The result is delivered to the event
 *          callback set with ml_service_set_event_cb(), as described in the
 *          file details: from the message thread for the single type, and
 *          from the pipeline's streaming thread for the pipeline type. An
 *          error in the processing is not returned here; it is delivered as an
 *          ML_SERVICE_EVENT_MESSAGE event.
 *          This is the asynchronous counterpart of ml_single_invoke() and
 *          ml_service_query_request(), which return the output to the caller.
 *          For the pipeline type, the extension pushes its copy with
 *          ml_pipeline_src_input_data(); the caller does not use that function
 *          or the pipeline handle.
 *          It may be called from any thread, also before ml_service_start()
 *          and after ml_service_stop(). The requests are processed in the
 *          order they were queued.
 * @remarks The caller keeps the ownership of @a data and may release or reuse
 *          it as soon as this returns.
 * @param[in] mls The ml-service handle of an extension.
 * @param[in] name The name of the input node (pipeline type). For the single
 *            type it is ignored and may be NULL.
 * @param[in] data The input tensors data. It is not kept after the return.
 * @return @c 0 on success. Otherwise a negative error value.
 * @retval #ML_ERROR_NONE Successful; the data is queued.
 * @retval #ML_ERROR_INVALID_PARAMETER For the pipeline type, @a name is NULL,
 *         empty, or not an input node of the configuration; or @a data is
 *         not a valid tensors data handle.
 * @retval #ML_ERROR_STREAMS_PIPE The queue already holds "max_input" requests.
 * @retval #ML_ERROR_OUT_OF_MEMORY Failed to allocate the message or to copy
 *         @a data.
 *
 * Example of the difference from ml_single_invoke():
 * @code
 * // ml_single_invoke (): the caller waits, and gets the output.
 * ml_tensors_data_h output;
 * ml_single_invoke (single, input, &output);
 * ml_tensors_data_destroy (output);
 *
 * // ml_service_request () with an extension: only the status is returned.
 * // The output arrives in the event callback as ML_SERVICE_EVENT_NEW_DATA.
 * status = ml_service_request (service, NULL, input);
 * if (status == ML_ERROR_STREAMS_PIPE) {
 *   // The queue is full; wait for some events and request again.
 * }
 * @endcode
 */
int _ml_service_extension_request (ml_service_s *mls, const char *name, const ml_tensors_data_h data);

#ifdef __cplusplus
}
#endif /* __cplusplus */
#endif /* __ML_API_SERVICE_EXTENSION_H__ */
