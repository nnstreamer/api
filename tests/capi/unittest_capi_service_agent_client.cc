/**
 * @file        unittest_capi_service_agent_client.cc
 * @date        20 Jul 2022
 * @brief       Unit test for ML Service C-API.
 * @see         https://github.com/nnstreamer/api
 * @author      Yongjoo Ahn <yongjoo1.ahn@samsung.com>
 * @bug         No known bugs
 */

#include <gtest/gtest.h>
#include <ml-api-inference-pipeline-internal.h>
#include <ml-api-internal.h>
#include <ml-api-service-private.h>
#include <ml-api-service.h>

#include <netinet/in.h>
#include <netinet/tcp.h>
#include "unittest_util.h"

/**
 * @brief Test base class for Database of ML Service API.
 */
class MLServiceAgentTest : public ::testing::Test
{
  protected:
  static GTestDBus *dbus;

  /**
   * @brief Setup method for entire testsuite.
   */
  static void SetUpTestSuite ()
  {
    g_autofree gchar *services_dir
        = g_build_filename (EXEC_PREFIX, "ml-test", "services", NULL);

    dbus = g_test_dbus_new (G_TEST_DBUS_NONE);
    ASSERT_NE (nullptr, dbus);

    g_test_dbus_add_service_dir (dbus, services_dir);

    g_test_dbus_up (dbus);
  }

  /**
   * @brief Teardown method for entire testsuite.
   */
  static void TearDownTestSuite ()
  {
    g_test_dbus_down (dbus);
    g_object_unref (dbus);
  }
};

/**
 * @brief GTestDbus object to run ml-agent.
 */
GTestDBus *MLServiceAgentTest::dbus = nullptr;

/**
 * @brief use case of using service api and agent
 */
TEST_F (MLServiceAgentTest, usecase_00)
{
  int status;

  const gchar *service_name = "simple_query_server_for_test";
  gchar *pipeline_desc;

  guint port = get_available_port ();
  EXPECT_TRUE (port > 0);

  /* create server pipeline */
  pipeline_desc = g_strdup_printf (
      "tensor_query_serversrc port=%u num-buffers=10 ! other/tensors,num_tensors=1,dimensions=3:4:4:1,types=uint8,format=static,framerate=0/1 ! tensor_query_serversink async=false",
      port);

  status = ml_service_pipeline_set (service_name, pipeline_desc);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *ret_pipeline;
  status = ml_service_pipeline_get (service_name, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (pipeline_desc, ret_pipeline);
  g_free (ret_pipeline);

  ml_service_h service;
  ml_pipeline_state_e state;
  status = ml_service_pipeline_launch (service_name, &service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  status = ml_service_start (service);
  EXPECT_EQ (ML_ERROR_NONE, status);
  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PLAYING, state);

  /* create client pipeline */
  guint sink_port = get_available_port ();
  EXPECT_TRUE (sink_port > 0);

  gchar *client_pipeline_desc = g_strdup_printf (
      "videotestsrc num-buffers=10 ! videoconvert ! videoscale ! video/x-raw,width=4,height=4,format=RGB,framerate=10/1 ! tensor_converter ! other/tensors,num_tensors=1,format=static ! tensor_query_client dest-port=%u port=%u ! fakesink sync=true",
      port, sink_port);

  status = ml_service_pipeline_set ("client", client_pipeline_desc);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_service_h client;
  status = ml_service_pipeline_launch ("client", &client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_start (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_stop (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_destroy (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_stop (service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  /* destroy the pipeline */
  status = ml_service_destroy (service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* delete finished service */
  status = ml_service_pipeline_delete (service_name);
  EXPECT_EQ (ML_ERROR_NONE, status);
  status = ml_service_pipeline_delete ("client");
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* it would fail if get the removed service */
  status = ml_service_pipeline_get (service_name, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  g_free (pipeline_desc);
  g_free (client_pipeline_desc);
}

/**
 * @brief use case of using service api and agent
 */
TEST_F (MLServiceAgentTest, usecase_01)
{
  int status;

  const gchar *service_name = "simple_query_server_for_test";
  gchar *pipeline_desc;

  guint port = get_available_port ();
  EXPECT_TRUE (port > 0);

  /* create server pipeline */
  pipeline_desc = g_strdup_printf (
      "tensor_query_serversrc port=%u num-buffers=10 ! other/tensors,num_tensors=1,dimensions=3:4:4:1,types=uint8,format=static,framerate=0/1 ! tensor_query_serversink async=false",
      port);

  status = ml_service_pipeline_set (service_name, pipeline_desc);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *ret_pipeline;
  status = ml_service_pipeline_get (service_name, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (pipeline_desc, ret_pipeline);
  g_free (ret_pipeline);

  ml_service_h service;
  ml_pipeline_state_e state;
  status = ml_service_pipeline_launch (service_name, &service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  status = ml_service_start (service);
  EXPECT_EQ (ML_ERROR_NONE, status);
  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PLAYING, state);

  /* create client pipeline */
  guint sink_port = get_available_port ();
  EXPECT_TRUE (sink_port > 0);

  gchar *client_pipeline_desc = g_strdup_printf (
      "videotestsrc num-buffers=10 ! videoconvert ! videoscale ! video/x-raw,width=4,height=4,format=RGB,framerate=10/1 ! tensor_converter ! other/tensors,num_tensors=1,format=static ! tensor_query_client dest-port=%u port=%u ! fakesink sync=true",
      port, sink_port);

  ml_pipeline_h client;
  status = ml_pipeline_construct (client_pipeline_desc, NULL, NULL, &client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_pipeline_start (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_pipeline_stop (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_pipeline_destroy (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_stop (service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_usleep (1 * 1000 * 1000);

  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  /* destroy the pipeline */
  status = ml_service_destroy (service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* delete finished service */
  status = ml_service_pipeline_delete (service_name);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* it would fail if get the removed service */
  status = ml_service_pipeline_get (service_name, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  g_free (pipeline_desc);
  g_free (client_pipeline_desc);
}

/**
 * @brief Test ml_service_pipeline_set with invalid param.
 */
TEST_F (MLServiceAgentTest, set_pipeline_00_n)
{
  int status;
  status = ml_service_pipeline_set (NULL, "some pipeline");
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_set with invalid param.
 */
TEST_F (MLServiceAgentTest, set_pipeline_01_n)
{
  int status;
  status = ml_service_pipeline_set ("some key", NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_get with invalid param.
 */
TEST_F (MLServiceAgentTest, get_pipeline_00_n)
{
  int status;
  gchar *ret_pipeline = NULL;
  status = ml_service_pipeline_get (NULL, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_get with invalid param.
 */
TEST_F (MLServiceAgentTest, get_pipeline_01_n)
{
  int status;
  status = ml_service_pipeline_get ("some key", NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_delete with invalid param.
 */
TEST_F (MLServiceAgentTest, delete_pipeline_00_n)
{
  int status;
  status = ml_service_pipeline_delete (NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_delete with invalid param.
 */
TEST_F (MLServiceAgentTest, delete_pipeline_01_n)
{
  int status;
  status = ml_service_pipeline_set ("some key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("invalid key");
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_pipeline_delete ("some key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_pipeline_delete with invalid param.
 */
TEST_F (MLServiceAgentTest, delete_pipeline_02_n)
{
  int status;
  status = ml_service_pipeline_set ("some key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("some key");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("some key");
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_launch with invalid param.
 */
TEST_F (MLServiceAgentTest, launch_pipeline_00_n)
{
  int status;
  status = ml_service_pipeline_launch (NULL, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_launch with invalid key.
 */
TEST_F (MLServiceAgentTest, launch_pipeline_01_n)
{
  int status;
  ml_service_h service_h = NULL;
  status = ml_service_pipeline_launch (NULL, &service_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_pipeline_launch ("invalid key", &service_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  /* service_h is still NULL */
  status = ml_service_destroy (service_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_launch with invalid pipeline.
 */
TEST_F (MLServiceAgentTest, launch_pipeline_02_n)
{
  int status;
  ml_service_h h;

  status = ml_service_pipeline_set ("key", "invalid_element ! invalid_element");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  EXPECT_EQ (ML_ERROR_STREAMS_PIPE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_pipeline_launch with invalid tensor_filer.
 */
TEST_F (MLServiceAgentTest, launch_pipeline_03_n)
{
  int status;
  ml_service_h h;

  status = ml_service_pipeline_set ("key",
      "appsrc name=appsrc ! "
      "other/tensors,dimensions=(string)1:1:1:1:1:1:1:1,types=(string)float32,framerate=(fraction)0/1 ! "
      "tensor_filter framework=tensorflow-lite model=invalid_path.tflite ! "
      "tensor_sink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  EXPECT_EQ (ML_ERROR_STREAMS_PIPE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_start with invalid param.
 */
TEST_F (MLServiceAgentTest, start_pipeline_00_n)
{
  int status;
  status = ml_service_start (NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_stop with invalid param.
 */
TEST_F (MLServiceAgentTest, stop_pipeline_00_n)
{
  int status;
  status = ml_service_stop (NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_pipeline_get_state with invalid param.
 */
TEST_F (MLServiceAgentTest, get_pipeline_state_00_n)
{
  int status;
  ml_service_h h;
  ml_pipeline_state_e state;

  status = ml_service_pipeline_get_state (NULL, &state);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_get_state (h, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_pipeline_get_state with a handle which is not a pipeline service.
 */
TEST_F (MLServiceAgentTest, get_pipeline_state_01_n)
{
  int status;
  ml_service_h h = NULL;
  ml_pipeline_state_e state;
  const ml_service_type_e types[] = { ML_SERVICE_TYPE_CLIENT_QUERY,
    ML_SERVICE_TYPE_OFFLOADING, ML_SERVICE_TYPE_EXTENSION };

  status = ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  ASSERT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_get_state (h, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  /* The private data still holds the id of a live pipeline, so only the type check can refuse it. */
  ml_service_s *mls = (ml_service_s *) h;
  for (guint i = 0; i < G_N_ELEMENTS (types); i++) {
    mls->type = types[i];
    state = ML_PIPELINE_STATE_PLAYING;

    status = ml_service_pipeline_get_state (h, &state);
    EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
    EXPECT_EQ (ML_PIPELINE_STATE_UNKNOWN, state);
  }

  mls->type = ML_SERVICE_TYPE_SERVER_PIPELINE;
  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_destroy with invalid param.
 */
TEST_F (MLServiceAgentTest, destroy_00_n)
{
  int status;
  status = ml_service_destroy (NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_destroy with explicit invalid param.
 */
TEST_F (MLServiceAgentTest, destroy_01_n)
{
  int status;
  ml_service_h h;

  status = ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_service_s *mls = (ml_service_s *) h;

  /* invalid type */
  mls->type = ML_SERVICE_TYPE_MAX;
  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  mls->type = ML_SERVICE_TYPE_SERVER_PIPELINE;
  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service APIs with invalid handle.
 */
TEST_F (MLServiceAgentTest, explicit_invalid_handle_00_n)
{
  int status;
  ml_service_h h;

  status = ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_service_s *mls = (ml_service_s *) h;
  _ml_service_server_s *server = (_ml_service_server_s *) mls->priv;
  gint64 _id = server->id;
  server->id = 1; /* explicitly set id as invalid number */

  status = ml_service_start (h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_stop (h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  ml_pipeline_state_e state;
  status = ml_service_pipeline_get_state (h, &state);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  server->id = _id;
  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Data shared with the thread that replaces the information.
 */
typedef struct {
  ml_service_h handle;
  const gchar *values[2];
  gint stop; /**< Accessed atomically. */
  gint num_set; /**< Accessed atomically. */
  gint num_failed; /**< Accessed atomically. */
} info_race_data_s;

/**
 * @brief Thread to replace the information while the test reads it.
 */
static gpointer
_info_race_set_thread (gpointer user_data)
{
  info_race_data_s *data = (info_race_data_s *) user_data;
  guint i = 0;

  while (!g_atomic_int_get (&data->stop)) {
    if (ml_service_set_information (data->handle, "race-key", data->values[i++ % 2]) == ML_ERROR_NONE)
      g_atomic_int_inc (&data->num_set);
    else
      g_atomic_int_inc (&data->num_failed);
  }

  return NULL;
}

/**
 * @brief Test ml_service_get_information while another thread replaces the same information.
 */
TEST_F (MLServiceAgentTest, information_get_set_race)
{
  int status;
  ml_service_h h = NULL;
  info_race_data_s data = { 0 };
  gchar value_a[64], value_b[64];
  GThread *thread;
  gint64 deadline;
  guint i, num_get = 0U, num_invalid = 0U;

  memset (value_a, 'a', sizeof (value_a) - 1);
  value_a[sizeof (value_a) - 1] = '\0';
  memset (value_b, 'b', sizeof (value_b) - 1);
  value_b[sizeof (value_b) - 1] = '\0';

  status = ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &h);
  ASSERT_EQ (ML_ERROR_NONE, status);

  status = ml_service_set_information (h, "race-key", value_a);
  EXPECT_EQ (ML_ERROR_NONE, status);

  data.handle = h;
  data.values[0] = value_b;
  data.values[1] = value_a;
  thread = g_thread_new ("info-race", _info_race_set_thread, &data);

  /* Start reading once the information is being replaced. */
  deadline = g_get_monotonic_time () + 10 * G_TIME_SPAN_SECOND;
  while (g_atomic_int_get (&data.num_set) == 0 && g_get_monotonic_time () < deadline)
    g_thread_yield ();

  /* The string read back must always be one of the values set, never a freed one. */
  deadline = g_get_monotonic_time () + 2 * G_TIME_SPAN_SECOND;
  for (i = 0; i < 200000U && g_get_monotonic_time () < deadline; i++) {
    gchar *value = NULL;

    status = ml_service_get_information (h, "race-key", &value);
    num_get++;
    if (status != ML_ERROR_NONE || value == NULL
        || (g_strcmp0 (value, value_a) != 0 && g_strcmp0 (value, value_b) != 0))
      num_invalid++;
    g_free (value);
  }

  g_atomic_int_set (&data.stop, 1);
  g_thread_join (thread);

  EXPECT_GT (num_get, 0U);
  EXPECT_EQ (0U, num_invalid);
  EXPECT_GT (g_atomic_int_get (&data.num_set), 1);
  EXPECT_EQ (0, g_atomic_int_get (&data.num_failed));

  status = ml_service_destroy (h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_delete ("key");
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief use case of using service api
 */
TEST_F (MLServiceAgentTest, query_client)
{
  int status;

  /* Set server pipeline and launch it */
  const gchar *service_name = "simple_query_server_for_test";
  int num_buffers = 5;
  guint server_port = get_available_port ();
  EXPECT_TRUE (server_port > 0);

  gchar *server_pipeline_desc = g_strdup_printf (
      "tensor_query_serversrc port=%u num-buffers=%d ! other/tensors,num_tensors=1,dimensions=3:4:4:1,types=uint8,format=static,framerate=0/1 ! tensor_query_serversink async=false sync=false",
      server_port, num_buffers);

  status = ml_service_pipeline_set (service_name, server_pipeline_desc);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *ret_pipeline;
  status = ml_service_pipeline_get (service_name, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (server_pipeline_desc, ret_pipeline);
  g_free (server_pipeline_desc);
  g_free (ret_pipeline);

  ml_service_h service;
  ml_pipeline_state_e state;
  status = ml_service_pipeline_launch (service_name, &service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  status = ml_service_start (service);
  EXPECT_EQ (ML_ERROR_NONE, status);
  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PLAYING, state);

  ml_service_h client;
  ml_option_h query_client_option = NULL;

  status = ml_option_create (&query_client_option);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *host = g_strdup ("localhost");
  status = ml_option_set (query_client_option, "host", host, g_free);
  EXPECT_EQ (ML_ERROR_NONE, status);

  guint client_port = get_available_port ();
  EXPECT_TRUE (client_port > 0);

  status = ml_option_set (query_client_option, "port", &client_port, NULL);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *dest_host = g_strdup ("localhost");
  status = ml_option_set (query_client_option, "dest-host", dest_host, g_free);
  EXPECT_EQ (ML_ERROR_NONE, status);

  guint dest_port = server_port;
  status = ml_option_set (query_client_option, "dest-port", &dest_port, NULL);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *connect_type = g_strdup ("TCP");
  status = ml_option_set (query_client_option, "connect-type", connect_type, g_free);
  EXPECT_EQ (ML_ERROR_NONE, status);

  guint timeout = 10000U;
  status = ml_option_set (query_client_option, "timeout", &timeout, NULL);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *caps_str = g_strdup (
      "other/tensors,num_tensors=1,format=static,types=uint8,dimensions=3:4:4:1,framerate=0/1");
  status = ml_option_set (query_client_option, "caps", caps_str, g_free);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* set input tensor */
  ml_tensors_info_h in_info;
  ml_tensor_dimension in_dim;
  ml_tensors_data_h input;

  ml_tensors_info_create (&in_info);
  in_dim[0] = 3;
  in_dim[1] = 4;
  in_dim[2] = 4;
  in_dim[3] = 1;

  ml_tensors_info_set_count (in_info, 1);
  ml_tensors_info_set_tensor_type (in_info, 0, ML_TENSOR_TYPE_UINT8);
  ml_tensors_info_set_tensor_dimension (in_info, 0, in_dim);

  status = ml_service_query_create (query_client_option, &client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_tensors_data_create (in_info, &input);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_TRUE (NULL != input);

  /* request output tensor with input tensor */
  for (int i = 0; i < num_buffers; ++i) {
    ml_tensors_data_h output;
    uint8_t *received;
    size_t input_data_size, output_data_size;
    uint8_t test_data = (uint8_t) i;

    ml_tensors_data_set_tensor_data (input, 0, &test_data, sizeof (uint8_t));

    status = ml_service_query_request (client, input, &output);
    EXPECT_EQ (ML_ERROR_NONE, status);
    EXPECT_TRUE (NULL != output);

    status = ml_tensors_info_get_tensor_size (in_info, 0, &input_data_size);
    EXPECT_EQ (ML_ERROR_NONE, status);

    status = ml_tensors_data_get_tensor_data (output, 0, (void **) &received, &output_data_size);
    EXPECT_EQ (ML_ERROR_NONE, status);
    EXPECT_EQ (input_data_size, output_data_size);
    EXPECT_EQ (test_data, received[0]);

    status = ml_tensors_data_destroy (output);
    EXPECT_EQ (ML_ERROR_NONE, status);
  }

  /* destroy client ml_service_h */
  status = ml_service_destroy (client);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* destroy server pipeline */
  status = ml_service_stop (service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (ML_PIPELINE_STATE_PAUSED, state);

  status = ml_service_destroy (service);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* delete finished service */
  status = ml_service_pipeline_delete (service_name);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* it would fail if get the removed service */
  status = ml_service_pipeline_get (service_name, &ret_pipeline);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  ml_option_destroy (query_client_option);
  ml_tensors_data_destroy (input);
  ml_tensors_info_destroy (in_info);
}

/**
 * @brief Test ml_service_query_create with invalid param.
 */
TEST_F (MLServiceAgentTest, query_create_00_n)
{
  int status;
  ml_option_h option = NULL;
  ml_service_h handle;

  status = ml_service_query_create (NULL, &handle);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_create (&option);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_query_create (option, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_destroy (option);
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_query_create with invalid param. caps must be set.
 */
TEST_F (MLServiceAgentTest, query_create_01_n)
{
  int status;
  ml_service_h client = NULL;
  ml_option_h invalid_option = NULL;

  status = ml_option_create (&invalid_option);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_query_create (invalid_option, &client);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_destroy (invalid_option);
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_query_create with invalid param.
 */
TEST_F (MLServiceAgentTest, query_create_02_n)
{
  int status;
  ml_service_h client = NULL;
  ml_option_h invalid_option = NULL;

  status = ml_option_create (&invalid_option);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *topic = g_strdup ("sample-topic");
  status = ml_option_set (invalid_option, "topic", topic, g_free);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gint some_int = 0;
  status = ml_option_set (invalid_option, "unknown-key", &some_int, NULL);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *caps_str = g_strdup ("some invalid caps");
  status = ml_option_set (invalid_option, "caps", caps_str, g_free);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_query_create (invalid_option, &client);
  EXPECT_EQ (ML_ERROR_STREAMS_PIPE, status);

  status = ml_option_destroy (invalid_option);
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_service_query_request with invalid param.
 */
TEST_F (MLServiceAgentTest, query_request_00_n)
{
  int status;
  ml_service_h handle;

  ml_tensor_dimension in_dim = { 0 };
  ml_tensors_info_h in_info;
  ml_tensors_data_h in_data, out_data;

  in_dim[0] = 2;
  in_dim[1] = 2;
  in_dim[2] = 2;
  in_dim[3] = 1;
  ml_tensors_info_create (&in_info);
  ml_tensors_info_set_count (in_info, 1);
  ml_tensors_info_set_tensor_type (in_info, 0, ML_TENSOR_TYPE_UINT8);
  ml_tensors_info_set_tensor_dimension (in_info, 0, in_dim);
  ml_tensors_data_create (in_info, &in_data);

  /* temporal condition for ml-service handle */
  ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  status = ml_service_pipeline_launch ("key", &handle);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* testcase for invalid param */
  status = ml_service_query_request (NULL, in_data, &out_data);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  /* Pass the type check so that the input and output checks are reached. */
  ((ml_service_s *) handle)->type = ML_SERVICE_TYPE_CLIENT_QUERY;
  status = ml_service_query_request (handle, NULL, &out_data);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
  status = ml_service_query_request (handle, in_data, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
  ((ml_service_s *) handle)->type = ML_SERVICE_TYPE_SERVER_PIPELINE;

  ml_service_destroy (handle);
  ml_service_pipeline_delete ("key");
  ml_tensors_data_destroy (in_data);
  ml_tensors_info_destroy (in_info);
}

/**
 * @brief Test ml_service_query_request with a handle which is not a query client.
 */
TEST_F (MLServiceAgentTest, query_request_01_n)
{
  int status;
  ml_service_h handle = NULL;
  ml_tensor_dimension in_dim = { 2, 2, 2, 1 };
  ml_tensors_info_h in_info;
  ml_tensors_data_h in_data, out_data;
  const ml_service_type_e types[] = { ML_SERVICE_TYPE_SERVER_PIPELINE,
    ML_SERVICE_TYPE_OFFLOADING, ML_SERVICE_TYPE_EXTENSION };

  status = ml_service_pipeline_set ("key", "videotestsrc ! fakesink");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_pipeline_launch ("key", &handle);
  ASSERT_EQ (ML_ERROR_NONE, status);

  ml_tensors_info_create (&in_info);
  ml_tensors_info_set_count (in_info, 1);
  ml_tensors_info_set_tensor_type (in_info, 0, ML_TENSOR_TYPE_UINT8);
  ml_tensors_info_set_tensor_dimension (in_info, 0, in_dim);
  ml_tensors_data_create (in_info, &in_data);

  /* Input and output are valid, so the handle type is the only invalid parameter. */
  ml_service_s *mls = (ml_service_s *) handle;
  for (guint i = 0; i < G_N_ELEMENTS (types); i++) {
    mls->type = types[i];
    out_data = NULL;

    status = ml_service_query_request (handle, in_data, &out_data);
    EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
    EXPECT_TRUE (out_data == NULL);
  }

  mls->type = ML_SERVICE_TYPE_SERVER_PIPELINE;
  status = ml_service_destroy (handle);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_service_pipeline_delete ("key");
  ml_tensors_data_destroy (in_data);
  ml_tensors_info_destroy (in_info);
}

/**
 * @brief Test ml_service_model_register with invalid param.
 */
TEST_F (MLServiceAgentTest, model_register_00_n)
{
  int status;

  const gchar *name = "some_model_name";
  const gchar *path = "/valid/path/to/some/model.tflite";

  const bool is_active = true;
  const gchar *desc = "some valid description";
  guint version;

  status = ml_service_model_register (NULL, path, is_active, desc, &version);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_register (name, NULL, is_active, desc, &version);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_register (name, path, is_active, desc, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_model_update_description with invalid param.
 */
TEST_F (MLServiceAgentTest, model_update_description_00_n)
{
  int status;

  const gchar *name = "some_model_name";
  const gchar *desc = "some valid description";
  guint version = 12345U;

  status = ml_service_model_update_description (NULL, version, desc);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_update_description (name, 0U, desc);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_update_description (name, version, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_update_description (name, version, desc);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_model_activate with invalid param.
 */
TEST_F (MLServiceAgentTest, model_activate_00_n)
{
  int status;
  status = ml_service_model_activate (NULL, 0U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_activate ("some_model_name", 0U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_activate ("some_model_name", 12345U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_model_get with invalid param.
 */
TEST_F (MLServiceAgentTest, model_get_00_n)
{
  int status;

  const gchar *name = "some_model_name";
  guint version = 12345U;
  ml_information_h info_h;

  status = ml_service_model_get (NULL, version, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_get (name, version, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_get (name, version, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_model_get with invalid param.
 */
TEST_F (MLServiceAgentTest, model_get_01_n)
{
  int status;

  const gchar *model_name = "some_invalid_model_name";

  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");
  gchar *test_model;
  unsigned int version;

  /* ml_service_model_register() requires absolute path to model, ignore this case. */
  if (root_path == NULL)
    return;

  test_model = g_build_filename (root_path, "tests", "test_models", "models",
      "some_invalid_model_name", NULL);
  ASSERT_FALSE (g_file_test (test_model, G_FILE_TEST_EXISTS));

  status = ml_service_model_delete (model_name, 0U);
  EXPECT_TRUE (status == ML_ERROR_NONE || status == ML_ERROR_INVALID_PARAMETER);

  status = ml_service_model_register (model_name, test_model, true, NULL, &version);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  ml_information_h info_h;
  status = ml_service_model_get (model_name, 987654321U, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_delete (model_name, version);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  g_free (test_model);
}

/**
 * @brief Test ml_service_model_get_activated with invalid param.
 */
TEST_F (MLServiceAgentTest, model_get_activated_00_n)
{
  int status;

  const gchar *name = "some_model_name";
  ml_information_h info_h;

  status = ml_service_model_get_activated (NULL, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_get_activated (name, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_get_activated (name, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_model_get_all with invalid param.
 */
TEST_F (MLServiceAgentTest, model_get_all_00_n)
{
  int status;

  const gchar *name = "some_model_name";
  ml_information_list_h info_list_h;

  status = ml_service_model_get_all (NULL, &info_list_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_get_all (name, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_get_all (name, &info_list_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_service_model_delete with invalid param.
 */
TEST_F (MLServiceAgentTest, model_delete_00_n)
{
  int status;

  const gchar *name = "some_model_name";
  guint version = 12345U;

  status = ml_service_model_delete (NULL, version);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_delete (name, version);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_delete (name, 0U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test ml_option_get with invalid param.
 */
TEST_F (MLServiceAgentTest, ml_option_get_00_n)
{
  int status;

  const gchar *key = "some_key";
  ml_option_h info_h;
  gchar *value;

  status = ml_option_create (&info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_option_get (NULL, key, (void **) &value);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_get (info_h, NULL, (void **) &value);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_get (info_h, key, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_get (info_h, key, (void **) &value);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_option_destroy (info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test _ml_information_list_create with invalid param.
 */
TEST_F (MLServiceAgentTest, ml_information_list_create_00_n)
{
  int status;

  status = _ml_information_list_create (NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);
}

/**
 * @brief Test _ml_information_list_add with invalid param.
 */
TEST_F (MLServiceAgentTest, ml_information_list_add_00_n)
{
  ml_information_h info_h = NULL;
  int status;

  status = _ml_information_create (&info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = _ml_information_list_add (NULL, info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_destroy (info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test _ml_information_list_add with invalid param.
 */
TEST_F (MLServiceAgentTest, ml_information_list_add_01_n)
{
  ml_information_list_h info_list_h = NULL;
  int status;

  status = _ml_information_list_create (&info_list_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = _ml_information_list_add (info_list_h, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_list_destroy (info_list_h);
  EXPECT_EQ (ML_ERROR_NONE, status);
}

/**
 * @brief Test ml_information_get with invalid param.
 */
TEST_F (MLServiceAgentTest, model_ml_information_get_00_n)
{
  int status;

  const gchar *model_name = "some_model_name";
  const gchar *model_desc = "desc-model-test";
  guint version;
  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");

  /* ml_service_model_register() requires absolute path to model, ignore this case. */
  if (root_path == NULL)
    return;

  gchar *test_model = g_build_filename (root_path, "tests", "test_models",
      "models", "mobilenet_v1_1.0_224_quant.tflite", NULL);
  ASSERT_TRUE (g_file_test (test_model, G_FILE_TEST_EXISTS));

  const gchar *key = "some_invalid_key";
  ml_information_h info_h = NULL;
  gchar *value;

  status = ml_service_model_delete (model_name, 0U);
  EXPECT_TRUE (status == ML_ERROR_NONE || status == ML_ERROR_INVALID_PARAMETER);

  status = ml_service_model_register (model_name, test_model, true, model_desc, &version);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_model_get (model_name, version, &info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  gchar *path;
  status = ml_information_get (info_h, "path", (void **) &path);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (test_model, path);

  gchar *description;
  status = ml_information_get (info_h, "description", (void **) &description);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (model_desc, description);


  status = ml_information_get (info_h, key, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_get (info_h, key, (void **) &value);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_get (info_h, NULL, (void **) &value);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_get (NULL, key, (void **) &value);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_destroy (info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_model_delete (model_name, 0U);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_free (test_model);
}

/**
 * @brief Test ml_information_list with invalid param.
 */
TEST_F (MLServiceAgentTest, model_ml_information_list_00_n)
{
  int status;

  const gchar *model_name = "some_model_name";
  guint version;
  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");

  /* ml_service_model_register() requires absolute path to model, ignore this case. */
  if (root_path == NULL)
    return;

  gchar *test_model = g_build_filename (root_path, "tests", "test_models",
      "models", "mobilenet_v1_1.0_224_quant.tflite", NULL);
  ASSERT_TRUE (g_file_test (test_model, G_FILE_TEST_EXISTS));

  status = ml_service_model_delete (model_name, 0U);
  EXPECT_TRUE (status == ML_ERROR_NONE || status == ML_ERROR_INVALID_PARAMETER);

  status = ml_service_model_register (model_name, test_model, true, NULL, &version);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_information_list_h info_list_h = NULL;
  status = ml_service_model_get_all (model_name, &info_list_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_information_list_length (info_list_h, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  unsigned int length = 0U;

  status = ml_information_list_length (NULL, &length);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_list_length (info_list_h, &length);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (1U, length);

  ml_information_h info_h = NULL;
  status = ml_information_list_get (NULL, 0U, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_list_get (info_list_h, 0U, NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_list_get (info_list_h, 1U, &info_h);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_list_get (info_list_h, 0U, &info_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_information_list_destroy (NULL);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_information_list_destroy (info_list_h);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_model_delete (model_name, 0U);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_free (test_model);
}

/**
 * @brief Test the usecase of ml_service for model.
 */
TEST_F (MLServiceAgentTest, model_scenario)
{
  int status;
  const gchar *key = "mobilenet_v1";
  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");
  gchar *test_model1, *test_model2;
  unsigned int version;

  /* ml_service_model_register() requires absolute path to model, ignore this case. */
  if (root_path == NULL)
    return;

  /* delete all model with the key before test */
  status = ml_service_model_delete (key, 0U);
  EXPECT_TRUE (status == ML_ERROR_NONE || status == ML_ERROR_INVALID_PARAMETER);

  test_model1 = g_build_filename (root_path, "tests", "test_models", "models",
      "mobilenet_v1_1.0_224_quant.tflite", NULL);
  ASSERT_TRUE (g_file_test (test_model1, G_FILE_TEST_EXISTS));

  status = ml_service_model_register (key, test_model1, true, "temp description", &version);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (1U, version);

  status = ml_service_model_update_description (key, version, "updated description");
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_model_update_description (key, 32U, "updated description");
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  test_model2 = g_build_filename (
      root_path, "tests", "test_models", "models", "add.tflite", NULL);
  ASSERT_TRUE (g_file_test (test_model2, G_FILE_TEST_EXISTS));

  status = ml_service_model_register (
      key, test_model2, false, "this is the temp tflite model", &version);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (version, 2U);

  ml_information_h activated_model_info;
  status = ml_service_model_get_activated (key, &activated_model_info);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_NE (activated_model_info, nullptr);

  gchar *test_description;
  status = ml_information_get (activated_model_info, "path", (void **) &test_description);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (test_description, test_model1);
  status = ml_information_destroy (activated_model_info);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_information_h _model_info = NULL;
  status = ml_service_model_get (key, 2U, &_model_info);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_NE (_model_info, nullptr);

  status = ml_information_get (_model_info, "path", (void **) &test_description);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (test_description, test_model2);
  status = ml_information_destroy (_model_info);
  EXPECT_EQ (ML_ERROR_NONE, status);

  ml_information_list_h info_list = NULL;
  unsigned int length = 0U;

  status = ml_service_model_get_all (key, &info_list);
  EXPECT_EQ (ML_ERROR_NONE, status);
  status = ml_information_list_length (info_list, &length);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (length, 2U);

  ml_information_h _info_h = NULL;
  for (guint i = 0; i < length; i++) {
    gchar *version_str;

    status = ml_information_list_get (info_list, i, &_info_h);
    EXPECT_EQ (ML_ERROR_NONE, status);

    status = ml_information_get (_info_h, "version", (void **) &version_str);
    EXPECT_EQ (ML_ERROR_NONE, status);
    if (g_ascii_strcasecmp (version_str, "1") == 0) {
      gchar *is_active;
      status = ml_information_get (_info_h, "active", (void **) &is_active);
      EXPECT_EQ (ML_ERROR_NONE, status);
      EXPECT_STREQ (is_active, "T");

      gchar *path;
      status = ml_information_get (_info_h, "path", (void **) &path);
      EXPECT_EQ (ML_ERROR_NONE, status);
      EXPECT_STREQ (path, test_model1);
    } else if (g_ascii_strcasecmp (version_str, "2") == 0) {
      gchar *is_active;
      status = ml_information_get (_info_h, "active", (void **) &is_active);
      EXPECT_EQ (ML_ERROR_NONE, status);
      EXPECT_STREQ (is_active, "F");

      gchar *path;
      status = ml_information_get (_info_h, "path", (void **) &path);
      EXPECT_EQ (ML_ERROR_NONE, status);
      EXPECT_STREQ (path, test_model2);
    } else {
      EXPECT_TRUE (false);
    }
  }

  status = ml_information_list_destroy (info_list);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* failed to delete the active model */
  status = ml_service_model_delete (key, 1U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  /* activate model with invalid version number */
  status = ml_service_model_activate (key, 91243U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_activate (key, 2U);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_service_model_get_activated (key, &activated_model_info);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_information_get (activated_model_info, "path", (gpointer *) &test_description);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_STREQ (test_description, test_model2);

  status = ml_information_destroy (activated_model_info);
  EXPECT_EQ (ML_ERROR_NONE, status);

  /* failed to delete the active model */
  status = ml_service_model_delete (key, 2U);
  EXPECT_EQ (ML_ERROR_INVALID_PARAMETER, status);

  status = ml_service_model_delete (key, 0U);
  EXPECT_EQ (ML_ERROR_NONE, status);

  g_free (test_model1);
  g_free (test_model2);
}

/**
 * @brief Test the usecase of ml_service for resource.
 */
TEST_F (MLServiceAgentTest, resource_scenario)
{
  int status;
  const gchar *key = "res_test";
  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");
  gchar *res_path[2];
  gchar *res_desc[2];
  guint i, length;
  ml_information_list_h info_list;
  ml_information_h info;

  /* Adding res file into ml-service-agent requires absolute path, ignore this case. */
  if (root_path == NULL)
    return;

  /* delete all resource with the key before test */
  status = ml_service_resource_delete (key);
  EXPECT_TRUE (status == ML_ERROR_NONE || status == ML_ERROR_INVALID_PARAMETER);

  res_path[0] = g_build_filename (root_path, "tests", "test_models", "models",
      "mobilenet_v1_1.0_224_quant.tflite", NULL);
  ASSERT_TRUE (g_file_test (res_path[0], G_FILE_TEST_EXISTS));

  res_path[1] = g_build_filename (
      root_path, "tests", "test_models", "models", "add.tflite", NULL);
  ASSERT_TRUE (g_file_test (res_path[1], G_FILE_TEST_EXISTS));

  res_desc[0] = g_strdup ("res1 description");
  res_desc[1] = g_strdup ("res2 description");

  for (i = 0; i < 2; i++) {
    status = ml_service_resource_add (key, res_path[i], res_desc[i]);
    EXPECT_EQ (ML_ERROR_NONE, status);
  }

  status = ml_service_resource_get (key, &info_list);
  EXPECT_EQ (ML_ERROR_NONE, status);

  status = ml_information_list_length (info_list, &length);
  EXPECT_EQ (ML_ERROR_NONE, status);
  EXPECT_EQ (length, 2U);

  for (i = 0; i < length; i++) {
    gchar *path, *desc;

    status = ml_information_list_get (info_list, i, &info);
    EXPECT_EQ (ML_ERROR_NONE, status);

    status = ml_information_get (info, "path", (void **) &path);
    EXPECT_EQ (ML_ERROR_NONE, status);
    EXPECT_STREQ (path, res_path[i]);

    status = ml_information_get (info, "description", (void **) &desc);
    EXPECT_EQ (ML_ERROR_NONE, status);
    EXPECT_STREQ (desc, res_desc[i]);
  }

  status = ml_information_list_destroy (info_list);
  EXPECT_EQ (ML_ERROR_NONE, status);

  for (i = 0; i < 2; i++) {
    g_free (res_path[i]);
    g_free (res_desc[i]);
  }
}

/**
 * @brief Negative testcase of ml-service-resource - add invalid param.
 */
TEST (MLServiceResource, addInvalidParam01_n)
{
  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");
  g_autofree gchar *test_model = NULL;
  int ret;

  /* Adding res file into ml-service-agent requires absolute path, ignore this case. */
  if (root_path == NULL)
    return;

  test_model = g_build_filename (root_path, "tests", "test_models", "models",
      "mobilenet_v1_1.0_224_quant.tflite", NULL);
  ASSERT_TRUE (g_file_test (test_model, G_FILE_TEST_EXISTS));

  ret = ml_service_resource_add (NULL, test_model, "unittest-add-resource");
  EXPECT_NE (ret, ML_ERROR_NONE);
}

/**
 * @brief Negative testcase of ml-service-resource - add invalid param.
 */
TEST (MLServiceResource, addInvalidParam02_n)
{
  int ret;

  ret = ml_service_resource_add ("unittest-res", NULL, "unittest-add-resource");
  EXPECT_NE (ret, ML_ERROR_NONE);
}

/**
 * @brief Negative testcase of ml-service-resource - add invalid param.
 */
TEST (MLServiceResource, addInvalidParam03_n)
{
  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");
  g_autofree gchar *test_model = NULL;
  int ret;

  /* Adding res file into ml-service-agent requires absolute path, ignore this case. */
  if (root_path == NULL)
    return;

  test_model = g_build_filename (root_path, "tests", "test_models", "models",
      "restest_invalid.tflite", NULL);

  ret = ml_service_resource_add ("unittest-res", test_model, "unittest-add-resource");
  EXPECT_NE (ret, ML_ERROR_NONE);
}

/**
 * @brief Negative testcase of ml-service-resource - delete invalid param.
 */
TEST (MLServiceResource, deleteInvalidParam01_n)
{
  int ret;

  ret = ml_service_resource_delete (NULL);
  EXPECT_NE (ret, ML_ERROR_NONE);
}

/**
 * @brief Negative testcase of ml-service-resource - get invalid param.
 */
TEST (MLServiceResource, getInvalidParam01_n)
{
  int ret;
  ml_information_h res = NULL;

  ret = ml_service_resource_get (NULL, &res);
  EXPECT_NE (ret, ML_ERROR_NONE);
}

/**
 * @brief Negative testcase of ml-service-resource - get invalid param.
 */
TEST (MLServiceResource, getInvalidParam02_n)
{
  int ret;

  ret = ml_service_resource_get ("unittest-res", NULL);
  EXPECT_NE (ret, ML_ERROR_NONE);
}

/**
 * @brief Negative test for pipeline. With DBus unconnected.
 */
TEST (MLServiceAgentTestDbusUnconnected, pipeline_n)
{
  int status;

  status = ml_service_pipeline_set ("test", "test");
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  gchar *ret_pipeline;
  status = ml_service_pipeline_get ("test", &ret_pipeline);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);


  ml_service_h service;
  status = ml_service_pipeline_launch ("test", &service);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  ml_service_s *mls = _ml_service_create_internal (ML_SERVICE_TYPE_SERVER_PIPELINE);
  ASSERT_TRUE (mls != NULL);
  _ml_service_server_s *server = g_new0 (_ml_service_server_s, 1);
  mls->priv = server;

  server->id = 1; /* explicitly set id as invalid number */

  service = (ml_service_h) mls;
  status = ml_service_start (service);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  status = ml_service_stop (service);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  ml_pipeline_state_e state;
  status = ml_service_pipeline_get_state (service, &state);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  status = ml_service_destroy (service);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  _ml_service_destroy_internal (mls);
}

/**
 * @brief Negative test for model. With DBus unconnected.
 */
TEST (MLServiceAgentTestDbusUnconnected, model_n)
{
  int status;

  const gchar *root_path = g_getenv ("MLAPI_SOURCE_ROOT_PATH");
  unsigned int version;

  /* ml_service_model_register() requires absolute path to model, ignore this case. */
  if (root_path == NULL)
    return;

  gchar *test_model = g_build_filename (root_path, "tests", "test_models",
      "models", "mobilenet_v1_1.0_224_quant.tflite", NULL);
  ASSERT_TRUE (g_file_test (test_model, G_FILE_TEST_EXISTS));

  status = ml_service_model_register ("test", test_model, false, "test", &version);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  g_free (test_model);

  status = ml_service_model_update_description ("test", 1U, "test");
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  status = ml_service_model_activate ("test", 1U);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  ml_information_h model_info;
  status = ml_service_model_get ("test", 1U, &model_info);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  status = ml_service_model_get_activated ("test", &model_info);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);

  ml_information_list_h info_list;
  status = ml_service_model_get_all ("test", &info_list);
  EXPECT_EQ (ML_ERROR_IO_ERROR, status);
}

/**
 * @brief Main gtest
 */
int
main (int argc, char **argv)
{
  int result = -1;

  try {
    testing::InitGoogleTest (&argc, argv);
  } catch (...) {
    g_warning ("catch 'testing::internal::<unnamed>::ClassUniqueToAlwaysTrue'");
  }

  _ml_initialize_gstreamer ();

  /* ignore tizen feature status while running the testcases */
  set_feature_state (ML_FEATURE, SUPPORTED);
  set_feature_state (ML_FEATURE_INFERENCE, SUPPORTED);
  set_feature_state (ML_FEATURE_SERVICE, SUPPORTED);

  try {
    result = RUN_ALL_TESTS ();
  } catch (...) {
    g_warning ("catch `testing::internal::GoogleTestFailureException`");
  }

  set_feature_state (ML_FEATURE, NOT_CHECKED_YET);
  set_feature_state (ML_FEATURE_INFERENCE, NOT_CHECKED_YET);
  set_feature_state (ML_FEATURE_SERVICE, NOT_CHECKED_YET);

  return result;
}
