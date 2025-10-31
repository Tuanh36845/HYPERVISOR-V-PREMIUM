using System;
using System.Net.Http;
using System.Text;
using System.Threading.Tasks;
using Newtonsoft.Json;

namespace AdminTool
{
    internal class AdminApiClient
    {
        private readonly HttpClient _client;
        private readonly string _serverUrl;
        private readonly string _adminPassword;

        public AdminApiClient(string serverUrl, string adminPassword)
        {
            _client = new HttpClient();
            _serverUrl = serverUrl;
            _adminPassword = adminPassword;
            _client.DefaultRequestHeaders.Add("Authorization", _adminPassword);
        }

        private async Task<(bool, string)> PostRequestAsync(string endpoint, object payload)
        {
            try
            {
                string jsonPayload = JsonConvert.SerializeObject(payload);
                var content = new StringContent(jsonPayload, Encoding.UTF8, "application/json");

                HttpResponseMessage response = await _client.PostAsync($"{_serverUrl}/{endpoint}", content);
                string responseString = await response.Content.ReadAsStringAsync();

                dynamic responseObject = JsonConvert.DeserializeObject(responseString);

                if (response.IsSuccessStatusCode)
                {
                    return (true, responseObject.message.ToString());
                }
                else
                {
                    return (false, $"Error: {responseObject.error}");
                }
            }
            catch (Exception ex)
            {
                return (false, $"Request failed: {ex.Message}");
            }
        }

        public async Task<(bool, string)> CreateKeysAsync(int count, int durationHours)
        {
            var payload = new { count, durationHours };
            return await PostRequestAsync("create-keys", payload);
        }

        public async Task<(bool, string)> BanKeyAsync(string licenseKey)
        {
            var payload = new { licenseKey };
            return await PostRequestAsync("ban-key", payload);
        }

        public async Task<(bool, string)> DeleteKeyAsync(string licenseKey)
        {
            var payload = new { licenseKey };
            return await PostRequestAsync("delete-key", payload);
        }
    }
}
